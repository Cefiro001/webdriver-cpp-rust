#pragma once

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#ifdef __linux__
#include <dirent.h>
#endif
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace cppwebdriver {
namespace peer_detail {

using Clock = std::chrono::steady_clock;

inline void check_deadline(Clock::time_point deadline)
{
    if (Clock::now() >= deadline) {
        throw std::runtime_error("Timed out verifying the WebDriver connection owner.");
    }
}

#ifdef _WIN32
using Socket = SOCKET;
using AddressLength = int;

template <typename Table, typename Row, typename Matches>
std::optional<DWORD> windows_owner(ULONG family, Matches matches, Clock::time_point deadline)
{
    std::vector<DWORD> buffer(1024);
    for (;;) {
        check_deadline(deadline);
        DWORD bytes = static_cast<DWORD>(buffer.size() * sizeof(DWORD));
        const auto error = GetExtendedTcpTable(buffer.data(), &bytes, FALSE, family,
                                               TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
        if (error == ERROR_INSUFFICIENT_BUFFER) {
            buffer.resize(bytes / sizeof(DWORD) + (bytes % sizeof(DWORD) != 0));
            continue;
        }
        if (error == ERROR_NOT_SUPPORTED && family == AF_INET6) {
            return std::nullopt;
        }
        if (error != NO_ERROR) {
            throw std::runtime_error("Cannot inspect the WebDriver TCP connection: " + std::to_string(error));
        }
        constexpr auto offset = offsetof(Table, table);
        const auto* data = reinterpret_cast<const unsigned char*>(buffer.data());
        if (bytes < offset || buffer.front() > (bytes - offset) / sizeof(Row)) {
            throw std::runtime_error("Invalid TCP owner table.");
        }
        for (DWORD index = 0; index < buffer.front(); ++index) {
            Row row;
            std::memcpy(&row, data + offset + index * sizeof(Row), sizeof(row));
            if (row.dwState == MIB_TCP_STATE_ESTAB && matches(row)) {
                return row.dwOwningPid;
            }
        }
        return std::nullopt;
    }
}

inline bool owns_connection(const sockaddr_in& server, const sockaddr_in& client,
                            std::uint32_t pid, Clock::time_point deadline)
{
    const auto ports_match = [&](DWORD local, DWORD remote) {
        return static_cast<u_short>(local) == server.sin_port && static_cast<u_short>(remote) == client.sin_port;
    };
    auto owner = windows_owner<MIB_TCPTABLE_OWNER_PID, MIB_TCPROW_OWNER_PID>(AF_INET,
        [&](const auto& row) {
            return row.dwLocalAddr == server.sin_addr.s_addr && row.dwRemoteAddr == client.sin_addr.s_addr &&
                   ports_match(row.dwLocalPort, row.dwRemotePort);
        }, deadline);
    if (!owner) {
        // A dual-stack listener can expose the server side as an IPv4-mapped IPv6 connection.
        const auto mapped = [](const in_addr& address) {
            std::array<unsigned char, 16> bytes{};
            bytes[10] = bytes[11] = 0xff;
            std::memcpy(bytes.data() + 12, &address, 4);
            return bytes;
        };
        const auto local = mapped(server.sin_addr);
        const auto remote = mapped(client.sin_addr);
        owner = windows_owner<MIB_TCP6TABLE_OWNER_PID, MIB_TCP6ROW_OWNER_PID>(AF_INET6,
            [&](const auto& row) {
                return std::memcmp(row.ucLocalAddr, local.data(), local.size()) == 0 &&
                       std::memcmp(row.ucRemoteAddr, remote.data(), remote.size()) == 0 &&
                       ports_match(row.dwLocalPort, row.dwRemotePort);
            }, deadline);
    }
    if (owner && *owner != 0 && *owner != pid) {
        throw std::runtime_error("WebDriver connection belongs to a different process.");
    }
    return owner == pid;
}

#else
using Socket = int;
using AddressLength = socklen_t;

#ifdef __linux__
inline void check_parent(const std::filesystem::path& process)
{
    const auto parent = getpid();
    if (std::filesystem::read_symlink("/proc/self") != std::to_string(parent)) {
        throw std::runtime_error("The procfs mount uses a different PID namespace.");
    }
    std::ifstream status(process / "status");
    for (std::string line; std::getline(status, line);) {
        if (line.starts_with("PPid:")) {
            std::istringstream value(line.substr(5));
            pid_t reported_parent{};
            if (value >> reported_parent && reported_parent == parent) {
                return;
            }
            break;
        }
    }
    throw std::runtime_error("WebDriver connection owner is not a verifiable child process.");
}

inline std::string proc_endpoint(const sockaddr_in& address, bool mapped)
{
    // procfs prints network address bytes as native-endian 32-bit words.
    std::ostringstream text;
    text << std::hex << std::uppercase << std::setfill('0');
    if (mapped) {
        text << "0000000000000000" << std::setw(8) << htonl(0x0000ffff);
    }
    text << std::setw(8) << address.sin_addr.s_addr << ':' << std::setw(4) << ntohs(address.sin_port);
    return text.str();
}

inline bool owns_connection(const sockaddr_in& server, const sockaddr_in& client,
                            const std::filesystem::path& process, Clock::time_point deadline)
{
    namespace fs = std::filesystem;
    for (bool mapped : {false, true}) {
        const auto table = mapped ? "/proc/net/tcp6" : "/proc/net/tcp";
        std::ifstream connections(table);
        if (!connections) {
            if (mapped && !fs::exists(table)) {
                continue;
            }
            throw std::runtime_error("Cannot read the kernel TCP connection table.");
        }
        const auto server_key = proc_endpoint(server, mapped);
        const auto client_key = proc_endpoint(client, mapped);
        for (std::string line; std::getline(connections, line);) {
            check_deadline(deadline);
            if (line.find(server_key) == std::string::npos) {
                continue;
            }
            std::istringstream fields(line);
            std::string slot, local, remote, state, discarded, inode;
            if (!(fields >> slot >> local >> remote >> state) ||
                local != server_key || remote != client_key || state != "01") {
                continue;
            }
            // tx/rx queues, timer, retransmissions, UID and timeout precede the inode.
            fields >> discarded >> discarded >> discarded >> discarded >> discarded >> inode;
            if (inode.empty() || inode == "0") {
                continue;
            }
            const auto socket_link = "socket:[" + inode + "]";
            for (const auto& entry : fs::directory_iterator(process / "fd")) {
                check_deadline(deadline);
                std::error_code error;
                const auto target = fs::read_symlink(entry.path(), error);
                if (error && error != std::errc::no_such_file_or_directory) {
                    throw fs::filesystem_error("Cannot inspect WebDriver descriptor", entry.path(), error);
                }
                if (!error && target == socket_link) {
                    check_parent(process);
                    return true;
                }
            }
            return false;
        }
        if (connections.bad()) {
            throw std::runtime_error("Cannot read the kernel TCP connection table.");
        }
    }
    return false;
}
#else
inline bool owns_connection(const sockaddr_in&, const sockaddr_in&, std::uint32_t, Clock::time_point)
{
    throw std::runtime_error("WebDriver connection ownership is unsupported on this platform.");
}
#endif
#endif

} // namespace peer_detail

class DriverPeer {
public:
    explicit DriverPeer(std::uint32_t pid)
#ifdef __linux__
        : directory_(opendir(("/proc/" + std::to_string(pid)).c_str()))
#else
        : pid_(pid)
#endif
    {
        if (pid == 0) {
            throw std::runtime_error("Expected a WebDriver child PID.");
        }
#ifdef __linux__
        if (!directory_) {
            throw std::runtime_error("Cannot open the WebDriver child process directory.");
        }
        peer_detail::check_parent(identity());
#endif
    }

#ifdef __linux__
    std::filesystem::path identity() const
    {
        if (!directory_) {
            throw std::runtime_error("WebDriver process directory is no longer available.");
        }
        // The open procfs directory refers to this process even if the numeric PID is later reused.
        return std::filesystem::path("/proc/self/fd") / std::to_string(dirfd(directory_.get()));
    }

private:
    struct CloseDirectory {
        void operator()(DIR* value) const noexcept { closedir(value); }
    };
    std::unique_ptr<DIR, CloseDirectory> directory_;
#else
    std::uint32_t identity() const noexcept { return pid_; }

private:
    // On Windows DriverService keeps the process handle alive for the entire verification lifetime.
    std::uint32_t pid_;
#endif
};

inline void verify_driver_peer(peer_detail::Socket socket, const DriverPeer& peer, peer_detail::Clock::time_point deadline)
{
    sockaddr_in client{}, server{};
    peer_detail::AddressLength client_size = sizeof(client), server_size = sizeof(server);
    if (getsockname(socket, reinterpret_cast<sockaddr*>(&client), &client_size) != 0 ||
        getpeername(socket, reinterpret_cast<sockaddr*>(&server), &server_size) != 0 ||
        client_size != sizeof(client) || server_size != sizeof(server) ||
        client.sin_family != AF_INET || server.sin_family != AF_INET ||
        (ntohl(client.sin_addr.s_addr) >> 24) != 127 || (ntohl(server.sin_addr.s_addr) >> 24) != 127) {
        throw std::runtime_error("Expected a connected IPv4 loopback WebDriver socket and a child PID.");
    }
    auto delay = std::chrono::milliseconds(5);
    for (;;) {
        peer_detail::check_deadline(deadline);
        // Match the accepted end of this exact connection, including the client's ephemeral port.
        if (peer_detail::owns_connection(server, client, peer.identity(), deadline)) {
            peer_detail::check_deadline(deadline);
            return;
        }
        std::this_thread::sleep_until((std::min)(deadline, peer_detail::Clock::now() + delay));
        delay = (std::min)(delay * 2, std::chrono::milliseconds(50));
    }
}

} // namespace cppwebdriver
