#pragma once

#include <cerrno>
#include <climits>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#include <winternl.h>
#include <Aclapi.h>
#include <sddl.h>
#ifdef _MSC_VER
#pragma comment(lib, "Advapi32.lib")
#pragma comment(lib, "ntdll.lib")
#endif
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace cppwebdriver::detail {

class LogFile {
public:
#ifdef _WIN32
    using Handle = HANDLE;
    static Handle invalid() { return INVALID_HANDLE_VALUE; }
#else
    using Handle = int;
    static Handle invalid() { return -1; }
#endif
    explicit LogFile(Handle handle = invalid()) : handle_(handle) {}
    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;
    LogFile(LogFile&& other) noexcept : handle_(other.release()) {}
    ~LogFile() {
        if (handle_ == invalid()) return;
#ifdef _WIN32
        CloseHandle(handle_);
#else
        close(handle_);
#endif
    }
    Handle get() const { return handle_; }
    Handle release() { return std::exchange(handle_, invalid()); }

    void write_line(std::string_view line) const noexcept {
#ifdef _WIN32
        DWORD written{};
        WriteFile(handle_, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
#else
        while (!line.empty()) {
            const auto written = write(handle_, line.data(), line.size());
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) break;
            line.remove_prefix(static_cast<std::size_t>(written));
        }
#endif
    }
private:
    Handle handle_;
};

inline std::runtime_error unsafe_log() {
    return std::runtime_error("Cannot open a private regular log file at the requested path.");
}

#ifdef _WIN32
inline bool local_drive_type(UINT type) {
    return type == DRIVE_FIXED || type == DRIVE_REMOVABLE || type == DRIVE_RAMDISK;
}

inline void check_local_volume(HANDLE root) {
    // A network redirector has no local volume GUID path. Check the pinned
    // root itself so a changed drive-letter mapping cannot redirect the walk.
    constexpr DWORD flags = VOLUME_NAME_GUID | FILE_NAME_OPENED;
    const auto size = GetFinalPathNameByHandleW(root, nullptr, 0, flags);
    if (!size || size > 32768) throw unsafe_log();
    std::wstring name(size, L'\0');
    const auto length = GetFinalPathNameByHandleW(root, name.data(), size, flags);
    if (!length || length >= size || !name.starts_with(LR"(\\?\Volume{)")) throw unsafe_log();
}

// Resolve exactly one name against an already verified directory object.
inline LogFile open_log_component(HANDLE parent, const std::filesystem::path& part,
                                  bool directory, PSECURITY_DESCRIPTOR descriptor = nullptr) {
    const auto& name = part.native();
    if (name.empty() || name.size() > USHRT_MAX / sizeof(wchar_t)) throw unsafe_log();
    const auto size = static_cast<USHORT>(name.size() * sizeof(wchar_t));
    UNICODE_STRING relative{size, size, const_cast<PWSTR>(name.data())};
    OBJECT_ATTRIBUTES attributes{};
    InitializeObjectAttributes(&attributes, &relative, OBJ_CASE_INSENSITIVE, parent, descriptor);
    IO_STATUS_BLOCK status{};
    HANDLE opened{};
    const auto result = NtCreateFile(&opened,
        SYNCHRONIZE | FILE_READ_ATTRIBUTES | (directory ? FILE_TRAVERSE : FILE_APPEND_DATA | READ_CONTROL),
        &attributes, &status, nullptr, FILE_ATTRIBUTE_NORMAL,
        directory ? FILE_SHARE_READ : FILE_SHARE_READ | FILE_SHARE_WRITE, FILE_OPEN_IF,
        FILE_OPEN_REPARSE_POINT | FILE_SYNCHRONOUS_IO_NONALERT |
            (directory ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE), nullptr, 0);
    if (result < 0) throw unsafe_log();
    return LogFile(opened);
}

// Verify the open file's owner and protected owner-only DACL. This also
// prevents an existing, permissively shared log from exposing service output.
inline void check_log_security(HANDLE file) {
    HANDLE token_handle{};
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token_handle)) throw unsafe_log();
    LogFile token(token_handle);
    DWORD length{};
    GetTokenInformation(token.get(), TokenOwner, nullptr, 0, &length);
    std::vector<BYTE> token_info(length);
    if (!GetTokenInformation(token.get(), TokenOwner, token_info.data(), length, &length)) throw unsafe_log();
    PSID owner{};
    PSECURITY_DESCRIPTOR descriptor{};
    if (GetSecurityInfo(file, SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
            &owner, nullptr, nullptr, nullptr, &descriptor) != ERROR_SUCCESS) throw unsafe_log();
    std::unique_ptr<void, decltype(&LocalFree)> security(descriptor, LocalFree);
    if (!EqualSid(owner, reinterpret_cast<TOKEN_OWNER*>(token_info.data())->Owner)) throw unsafe_log();
    LPWSTR encoded{};
    if (!ConvertSecurityDescriptorToStringSecurityDescriptorW(descriptor, SDDL_REVISION_1,
            DACL_SECURITY_INFORMATION, &encoded, nullptr)) throw unsafe_log();
    std::unique_ptr<void, decltype(&LocalFree)> encoded_guard(encoded, LocalFree);
    const std::wstring_view acl(encoded);
    if (acl != L"D:P(A;;FA;;;OW)" && acl != L"D:PAI(A;;FA;;;OW)") throw unsafe_log();
}
#endif

inline LogFile open_log(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    if (path.empty() || path.filename().empty() ||
        path.native().find(fs::path::value_type{}) != fs::path::string_type::npos) throw unsafe_log();
    const auto full_path = fs::absolute(path);
    for (const auto& part : full_path.relative_path()) {
        if (part == "..") throw unsafe_log();
#ifdef _WIN32
        if (part != "." && (part.native().find_first_of(L":/\\") != std::wstring::npos ||
                part.native().back() == L'.' || part.native().back() == L' ')) throw unsafe_log();
#endif
    }
    const auto parent = full_path.parent_path();
#ifdef _WIN32
    const auto drive = full_path.root_name().native();
    if (drive.size() != 2 || drive[1] != L':' || !full_path.has_root_directory()) throw unsafe_log();
    if (!local_drive_type(GetDriveTypeW(full_path.root_path().c_str()))) throw unsafe_log();
    std::vector<LogFile> ancestors;
    auto pin_directory = [&](LogFile pinned) {
        BY_HANDLE_FILE_INFORMATION info{};
        if (pinned.get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(pinned.get(), &info) ||
            !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) throw unsafe_log();
        ancestors.push_back(std::move(pinned));
    };
    pin_directory(LogFile(CreateFileW(full_path.root_path().c_str(), FILE_TRAVERSE | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr)));
    check_local_volume(ancestors.back().get());
    for (const auto& part : parent.relative_path()) {
        if (part != ".") pin_directory(open_log_component(ancestors.back().get(), part, true));
    }
    PSECURITY_DESCRIPTOR descriptor{};
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;FA;;;OW)", SDDL_REVISION_1,
            &descriptor, nullptr)) throw unsafe_log();
    std::unique_ptr<void, decltype(&LocalFree)> security(descriptor, LocalFree);
    auto file = open_log_component(ancestors.back().get(), full_path.filename(), false, descriptor);
    BY_HANDLE_FILE_INFORMATION info{};
    if (file.get() == INVALID_HANDLE_VALUE || GetFileType(file.get()) != FILE_TYPE_DISK ||
        !GetFileInformationByHandle(file.get(), &info) || info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) throw unsafe_log();
    check_log_security(file.get());
    return file;
#else
    constexpr int directory_flags = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
    std::vector<LogFile> ancestors;
    ancestors.emplace_back(open("/", directory_flags));
    auto check_directory = [&](bool final) {
        struct stat st{};
        if (fstat(ancestors.back().get(), &st) < 0 ||
            (st.st_uid != geteuid() && st.st_uid != 0) ||
            ((st.st_mode & 0022) && (final || !(st.st_mode & S_ISVTX)))) throw unsafe_log();
    };
    for (const auto& part : parent.relative_path()) {
        if (part == ".") continue;
        check_directory(false);
        const int dir = ancestors.back().get();
        int next = openat(dir, part.c_str(), directory_flags);
        if (next < 0 && errno == ENOENT) {
            if (mkdirat(dir, part.c_str(), 0700) < 0 && errno != EEXIST) throw unsafe_log();
            next = openat(dir, part.c_str(), directory_flags);
        }
        if (next < 0) throw unsafe_log();
        ancestors.emplace_back(next);
    }
    check_directory(true);
    const auto name = full_path.filename();
    const int dir = ancestors.back().get();
    constexpr int append_flags = O_WRONLY | O_APPEND | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK;
    auto private_file = [](const struct stat& st) {
        return S_ISREG(st.st_mode) && st.st_uid == geteuid() && st.st_nlink == 1 && !(st.st_mode & 0077);
    };
    int fd = openat(dir, name.c_str(), append_flags | O_CREAT | O_EXCL, 0600);
    if (fd < 0 && errno == EEXIST) {
        struct stat before{};
        if (fstatat(dir, name.c_str(), &before, AT_SYMLINK_NOFOLLOW) < 0 || !private_file(before)) throw unsafe_log();
        fd = openat(dir, name.c_str(), append_flags);
    }
    LogFile file(fd);
    struct stat after{};
    if (fd < 0 || fstat(fd, &after) < 0 || !private_file(after)) throw unsafe_log();
    return file;
#endif
}
} // namespace cppwebdriver::detail
