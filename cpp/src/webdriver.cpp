#include "cppwebdriver/webdriver.hpp"
#include "driver_peer.hpp"

#ifdef _WIN32
#include <WinSock2.h>
#include <Windows.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "log_file.hpp"
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <mutex>
#include <optional>
#include <sstream>
#include <thread>
#include <utility>
#include <variant>

namespace cppwebdriver {
namespace {

using namespace std::chrono_literals;
namespace fs = std::filesystem;

constexpr const char* kW3cElementKey = "element-6066-11e4-a52e-4f735466cecf";
constexpr std::size_t kMaxHttpBodyBytes = 64ull * 1024ull * 1024ull;
constexpr auto kDriverShutdownGracePeriod = std::chrono::milliseconds(100);

#ifdef _WIN32
int checked_int_size(std::size_t value, std::string_view name)
{
    if (value > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::runtime_error(std::string(name) + " is too large.");
    }
    return static_cast<int>(value);
}

std::wstring utf8_to_wide(std::string_view value)
{
    if (value.empty()) {
        return {};
    }
    const auto input_size = checked_int_size(value.size(), "UTF-8 string");
    const auto size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), input_size, nullptr, 0);
    if (size <= 0) {
        throw std::runtime_error("Failed to convert UTF-8 text to UTF-16.");
    }
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), input_size, result.data(), size);
    return result;
}

std::string wide_to_utf8(std::wstring_view value)
{
    if (value.empty()) {
        return {};
    }
    const auto input_size = checked_int_size(value.size(), "UTF-16 string");
    const auto size = WideCharToMultiByte(CP_UTF8, 0, value.data(), input_size, nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        throw std::runtime_error("Failed to convert UTF-16 text to UTF-8.");
    }
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), input_size, result.data(), size, nullptr, nullptr);
    return result;
}

std::string path_to_utf8(const fs::path& path)
{
    return wide_to_utf8(path.wstring());
}

std::string win32_error_message(DWORD error_code)
{
    LPWSTR buffer = nullptr;
    const auto size = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error_code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&buffer),
        0,
        nullptr);

    if (size == 0 || buffer == nullptr) {
        return "Win32 error " + std::to_string(error_code);
    }

    std::wstring message(buffer, size);
    LocalFree(buffer);
    while (!message.empty() && (message.back() == L'\r' || message.back() == L'\n' || message.back() == L'.' || message.back() == L' ')) {
        message.pop_back();
    }
    return wide_to_utf8(message);
}
#else
std::string path_to_utf8(const fs::path& path)
{
    return path.string();
}

std::string posix_error_message(int error_code)
{
    return std::strerror(error_code);
}
#endif

std::string now_for_log()
{
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    std::tm local_time{};
#ifdef _WIN32
    localtime_s(&local_time, &time);
#else
    localtime_r(&time, &local_time);
#endif
    std::ostringstream stream;
    stream << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S");
    return stream.str();
}

std::string lower_ascii(std::string_view value)
{
    std::string result(value);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return result;
}

std::string percent_encode_path_segment(std::string_view value)
{
    std::ostringstream stream;
    stream << std::uppercase << std::hex;
    for (const auto raw : value) {
        const auto ch = static_cast<unsigned char>(raw);
        const bool unreserved =
            (ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') ||
            ch == '-' || ch == '_' || ch == '.' || ch == '~';
        if (unreserved) {
            stream << static_cast<char>(ch);
        } else {
            stream << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(ch);
        }
    }
    return stream.str();
}

std::string css_string_literal(std::string_view value)
{
    std::string result = "\"";
    for (const auto raw : value) {
        const auto ch = static_cast<unsigned char>(raw);
        if (ch == '"' || ch == '\\') {
            result.push_back('\\');
            result.push_back(static_cast<char>(ch));
        } else if (ch < 0x20) {
            std::ostringstream escaped;
            escaped << '\\' << std::hex << std::uppercase << static_cast<int>(ch) << ' ';
            result += escaped.str();
        } else {
            result.push_back(static_cast<char>(ch));
        }
    }
    result.push_back('"');
    return result;
}

std::string css_escape_identifier(std::string_view value)
{
    std::string result;
    for (std::size_t index = 0; index < value.size(); ++index) {
        const auto ch = static_cast<unsigned char>(value[index]);
        const bool ascii_letter = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        const bool digit = ch >= '0' && ch <= '9';
        const bool safe = ascii_letter || digit || ch == '_' || ch == '-';
        if (safe && !(index == 0 && digit)) {
            result.push_back(static_cast<char>(ch));
            continue;
        }
        std::ostringstream escaped;
        escaped << '\\' << std::hex << std::uppercase << static_cast<int>(ch) << ' ';
        result += escaped.str();
    }
    return result;
}

class Logger {
public:
    explicit Logger(const DebugOptions& options)
        : dump_http_(options.enabled && options.dump_http)
    {
        if (options.enabled) {
            file_.emplace(detail::open_log(options.log_path.empty() ? fs::path("webdriver-http.log") : options.log_path));
        }
    }

    void log(std::string_view message)
    {
        if (!file_) {
            return;
        }
        std::lock_guard lock(mutex_);
        const auto line = "[" + now_for_log() + "] " + std::string(message) + "\n";
        file_->write_line(line);
    }

    void http_request(std::string_view method, std::size_t bytes)
    {
        if (dump_http_) {
            log("HTTP -> " + std::string(method) + " (" + std::to_string(bytes) + " body bytes)");
        }
    }

    void http_response(int status, std::size_t bytes)
    {
        if (dump_http_) {
            log("HTTP <- " + std::to_string(status) + " (" + std::to_string(bytes) + " body bytes)");
        }
    }

private:
    bool dump_http_ = false;
    std::optional<detail::LogFile> file_;
    std::mutex mutex_;
};

class Json {
public:
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json>;

    Json() : value_(nullptr) {}
    Json(std::nullptr_t) : value_(nullptr) {}
    Json(bool value) : value_(value) {}
    Json(int value) : value_(static_cast<double>(value)) {}
    Json(std::int64_t value) : value_(static_cast<double>(value)) {}
    Json(double value) : value_(value) {}
    Json(const char* value) : value_(std::string(value)) {}
    Json(std::string value) : value_(std::move(value)) {}
    Json(std::string_view value) : value_(std::string(value)) {}
    Json(Array value) : value_(std::move(value)) {}
    Json(Object value) : value_(std::move(value)) {}

    static Json array(std::initializer_list<Json> values)
    {
        return Json(Array(values));
    }

    static Json array(const std::vector<std::string>& values)
    {
        Array result;
        result.reserve(values.size());
        for (const auto& value : values) {
            result.emplace_back(value);
        }
        return Json(std::move(result));
    }

    static Json object(std::initializer_list<std::pair<std::string, Json>> values)
    {
        Object result;
        for (const auto& item : values) {
            result.emplace(item.first, item.second);
        }
        return Json(std::move(result));
    }

    bool is_null() const noexcept { return std::holds_alternative<std::nullptr_t>(value_); }
    bool is_string() const noexcept { return std::holds_alternative<std::string>(value_); }
    bool is_array() const noexcept { return std::holds_alternative<Array>(value_); }
    bool is_true() const noexcept { return std::get_if<bool>(&value_) && std::get<bool>(value_); }
    bool is_object() const noexcept { return std::holds_alternative<Object>(value_); }

    const std::string& as_string() const
    {
        return std::get<std::string>(value_);
    }

    const Array& as_array() const
    {
        return std::get<Array>(value_);
    }

    const Object& as_object() const
    {
        return std::get<Object>(value_);
    }

    Object& as_object()
    {
        return std::get<Object>(value_);
    }

    const Json* find(std::string_view key) const
    {
        if (!is_object()) {
            return nullptr;
        }
        const auto& object = as_object();
        const auto found = object.find(std::string(key));
        if (found == object.end()) {
            return nullptr;
        }
        return &found->second;
    }

    Json& operator[](std::string key)
    {
        if (!is_object()) {
            value_ = Object{};
        }
        return as_object()[std::move(key)];
    }

    std::string dump() const
    {
        std::ostringstream stream;
        write(stream);
        return stream.str();
    }

private:
    void write(std::ostringstream& stream) const
    {
        if (std::holds_alternative<std::nullptr_t>(value_)) {
            stream << "null";
        } else if (const auto* bool_value = std::get_if<bool>(&value_)) {
            stream << (*bool_value ? "true" : "false");
        } else if (const auto* number_value = std::get_if<double>(&value_)) {
            if (std::isfinite(*number_value) && std::floor(*number_value) == *number_value) {
                stream << static_cast<std::int64_t>(*number_value);
            } else {
                stream << std::setprecision(17) << *number_value;
            }
        } else if (const auto* string_value = std::get_if<std::string>(&value_)) {
            write_string(stream, *string_value);
        } else if (const auto* array_value = std::get_if<Array>(&value_)) {
            stream << '[';
            bool first = true;
            for (const auto& item : *array_value) {
                if (!first) {
                    stream << ',';
                }
                first = false;
                item.write(stream);
            }
            stream << ']';
        } else {
            const auto& object = std::get<Object>(value_);
            stream << '{';
            bool first = true;
            for (const auto& [key, item] : object) {
                if (!first) {
                    stream << ',';
                }
                first = false;
                write_string(stream, key);
                stream << ':';
                item.write(stream);
            }
            stream << '}';
        }
    }

    static void write_string(std::ostringstream& stream, std::string_view value)
    {
        stream << '"';
        for (const auto raw : value) {
            const auto ch = static_cast<unsigned char>(raw);
            switch (ch) {
            case '"': stream << "\\\""; break;
            case '\\': stream << "\\\\"; break;
            case '\b': stream << "\\b"; break;
            case '\f': stream << "\\f"; break;
            case '\n': stream << "\\n"; break;
            case '\r': stream << "\\r"; break;
            case '\t': stream << "\\t"; break;
            default:
                if (ch < 0x20) {
                    const auto flags = stream.flags();
                    const auto fill = stream.fill();
                    stream << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(ch) << std::dec;
                    stream.flags(flags);
                    stream.fill(fill);
                } else {
                    stream << static_cast<char>(ch);
                }
                break;
            }
        }
        stream << '"';
    }

    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value_;
};

class JsonParser {
public:
    explicit JsonParser(std::string_view input) : input_(input) {}

    Json parse()
    {
        skip_ws();
        auto result = parse_value(0);
        skip_ws();
        if (pos_ != input_.size()) {
            fail("Unexpected trailing characters.");
        }
        return result;
    }

private:
    void require_value_slot() const
    {
        if (values_remaining_ == 0) {
            fail("JSON response exceeds the supported value count.");
        }
    }

    Json parse_value(unsigned depth)
    {
        require_value_slot();
        --values_remaining_;
        skip_ws();
        if (pos_ >= input_.size()) {
            fail("Unexpected end of JSON.");
        }
        const auto ch = input_[pos_];
        if ((ch == '{' || ch == '[') && depth >= 64) {
            fail("JSON nesting exceeds the supported depth.");
        }
        if (ch == '"') {
            return Json(parse_string());
        }
        if (ch == '{') {
            return parse_object(depth + 1);
        }
        if (ch == '[') {
            return parse_array(depth + 1);
        }
        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch))) {
            return parse_number();
        }
        if (consume_literal("true")) {
            return Json(true);
        }
        if (consume_literal("false")) {
            return Json(false);
        }
        if (consume_literal("null")) {
            return Json(nullptr);
        }
        fail("Unexpected JSON token.");
    }

    Json parse_object(unsigned depth)
    {
        expect('{');
        Json::Object object;
        skip_ws();
        if (try_consume('}')) {
            return Json(std::move(object));
        }
        while (true) {
            require_value_slot();
            skip_ws();
            const auto key = parse_string();
            skip_ws();
            expect(':');
            object.emplace(key, parse_value(depth));
            skip_ws();
            if (try_consume('}')) {
                break;
            }
            expect(',');
        }
        return Json(std::move(object));
    }

    Json parse_array(unsigned depth)
    {
        expect('[');
        Json::Array array;
        skip_ws();
        if (try_consume(']')) {
            return Json(std::move(array));
        }
        while (true) {
            array.emplace_back(parse_value(depth));
            skip_ws();
            if (try_consume(']')) {
                break;
            }
            expect(',');
        }
        return Json(std::move(array));
    }

    Json parse_number()
    {
        const auto start = pos_;
        if (peek('-')) {
            ++pos_;
        }
        consume_digits();
        if (peek('.')) {
            ++pos_;
            consume_digits();
        }
        if (peek('e') || peek('E')) {
            ++pos_;
            if (peek('+') || peek('-')) {
                ++pos_;
            }
            consume_digits();
        }
        const auto text = std::string(input_.substr(start, pos_ - start));
        return Json(std::stod(text));
    }

    std::string parse_string()
    {
        expect('"');
        std::string result;
        while (pos_ < input_.size()) {
            const auto ch = static_cast<unsigned char>(input_[pos_++]);
            if (ch == '"') {
                return result;
            }
            if (ch != '\\') {
                result.push_back(static_cast<char>(ch));
                continue;
            }
            if (pos_ >= input_.size()) {
                fail("Invalid JSON string escape.");
            }
            const auto escaped = input_[pos_++];
            switch (escaped) {
            case '"': result.push_back('"'); break;
            case '\\': result.push_back('\\'); break;
            case '/': result.push_back('/'); break;
            case 'b': result.push_back('\b'); break;
            case 'f': result.push_back('\f'); break;
            case 'n': result.push_back('\n'); break;
            case 'r': result.push_back('\r'); break;
            case 't': result.push_back('\t'); break;
            case 'u': {
                auto codepoint = parse_hex4();
                if (codepoint >= 0xD800 && codepoint <= 0xDBFF) {
                    const auto save = pos_;
                    if (try_consume('\\') && try_consume('u')) {
                        const auto low = parse_hex4();
                        if (low >= 0xDC00 && low <= 0xDFFF) {
                            codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                        } else {
                            pos_ = save;
                        }
                    } else {
                        pos_ = save;
                    }
                }
                append_utf8(result, codepoint);
                break;
            }
            default:
                fail("Invalid JSON string escape.");
            }
        }
        fail("Unterminated JSON string.");
    }

    std::uint32_t parse_hex4()
    {
        if (pos_ + 4 > input_.size()) {
            fail("Invalid Unicode escape.");
        }
        std::uint32_t value = 0;
        for (int index = 0; index < 4; ++index) {
            const auto ch = static_cast<unsigned char>(input_[pos_++]);
            value <<= 4;
            if (ch >= '0' && ch <= '9') {
                value += ch - '0';
            } else if (ch >= 'a' && ch <= 'f') {
                value += ch - 'a' + 10;
            } else if (ch >= 'A' && ch <= 'F') {
                value += ch - 'A' + 10;
            } else {
                fail("Invalid Unicode escape.");
            }
        }
        return value;
    }

    static void append_utf8(std::string& target, std::uint32_t codepoint)
    {
        if (codepoint <= 0x7F) {
            target.push_back(static_cast<char>(codepoint));
        } else if (codepoint <= 0x7FF) {
            target.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
            target.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        } else if (codepoint <= 0xFFFF) {
            target.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
            target.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            target.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        } else {
            target.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
            target.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
            target.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            target.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
    }

    void consume_digits()
    {
        const auto start = pos_;
        while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
        if (start == pos_) {
            fail("Expected digits.");
        }
    }

    bool consume_literal(std::string_view literal)
    {
        if (input_.substr(pos_, literal.size()) != literal) {
            return false;
        }
        pos_ += literal.size();
        return true;
    }

    bool peek(char expected) const
    {
        return pos_ < input_.size() && input_[pos_] == expected;
    }

    bool try_consume(char expected)
    {
        if (!peek(expected)) {
            return false;
        }
        ++pos_;
        return true;
    }

    void expect(char expected)
    {
        if (!try_consume(expected)) {
            fail(std::string("Expected '") + expected + "'.");
        }
    }

    void skip_ws()
    {
        while (pos_ < input_.size() && std::isspace(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
    }

    [[noreturn]] void fail(std::string message) const
    {
        throw std::runtime_error(message + " JSON offset=" + std::to_string(pos_));
    }

    std::string_view input_;
    std::size_t pos_ = 0;
    std::size_t values_remaining_ = 65'536;
};

struct HttpResponse {
    int status = 0;
    std::string body;
};

using HttpClock = std::chrono::steady_clock;
using HttpDeadline = HttpClock::time_point;

HttpDeadline deadline_after(std::chrono::milliseconds timeout)
{
    const auto now = HttpClock::now();
    if (timeout <= 0ms) {
        return now;
    }
    if (timeout >= std::chrono::duration_cast<std::chrono::milliseconds>(HttpDeadline::max() - now)) {
        return HttpDeadline::max();
    }
    return now + timeout;
}

void check_deadline(HttpDeadline deadline)
{
    if (HttpClock::now() >= deadline) {
        throw std::runtime_error("WebDriver HTTP request timed out.");
    }
}

#ifdef _WIN32
using NativeSocket = SOCKET;
constexpr auto invalid_socket = INVALID_SOCKET;
using SocketLength = int;
int socket_error() { return WSAGetLastError(); }
bool socket_interrupted(int error) { return error == WSAEINTR; }
bool socket_would_block(int error) { return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS; }

class WinsockRuntime {
public:
    WinsockRuntime()
    {
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            throw std::runtime_error("WSAStartup failed.");
        }
    }
    ~WinsockRuntime() { WSACleanup(); }
};
#else
using NativeSocket = int;
constexpr auto invalid_socket = -1;
using SocketLength = socklen_t;
int socket_error() { return errno; }
bool socket_interrupted(int error) { return error == EINTR; }
bool socket_would_block(int error) { return error == EAGAIN || error == EWOULDBLOCK || error == EINPROGRESS; }
#endif

[[noreturn]] void throw_socket_error(const char* operation, int error)
{
    throw std::runtime_error(std::string(operation) + " failed (socket error " + std::to_string(error) + ").");
}

class HttpSocket {
public:
    HttpSocket() : handle_(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))
    {
        if (handle_ == invalid_socket) {
            throw_socket_error("socket", socket_error());
        }
    }

    ~HttpSocket()
    {
#ifdef _WIN32
        closesocket(handle_);
#else
        close(handle_);
#endif
    }

    HttpSocket(const HttpSocket&) = delete;
    HttpSocket& operator=(const HttpSocket&) = delete;
    NativeSocket get() const noexcept { return handle_; }

    void connect_to(const std::string& host, std::uint16_t port, HttpDeadline deadline)
    {
        check_deadline(deadline);
#ifdef _WIN32
        unsigned long enabled = 1;
        if (ioctlsocket(handle_, FIONBIO, &enabled) != 0) {
            throw_socket_error("ioctlsocket", socket_error());
        }
#else
        const int flags = fcntl(handle_, F_GETFL);
        if (flags < 0 || fcntl(handle_, F_SETFL, flags | O_NONBLOCK) < 0) {
            throw_socket_error("fcntl", socket_error());
        }
#if defined(SO_NOSIGPIPE) && !defined(MSG_NOSIGNAL)
        const int enabled = 1;
        if (setsockopt(handle_, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) < 0) {
            throw_socket_error("setsockopt", socket_error());
        }
#elif !defined(MSG_NOSIGNAL)
        throw std::runtime_error("This platform cannot suppress SIGPIPE on a driver socket.");
#endif
#endif
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        if (inet_pton(AF_INET, host.c_str(), &address.sin_addr) != 1) {
            throw std::runtime_error("Invalid WebDriver service address.");
        }
        if (connect(handle_, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0) {
            return;
        }
        const int error = socket_error();
        if (!socket_would_block(error) && !socket_interrupted(error)) {
            throw_socket_error("connect", error);
        }
        wait(true, deadline);
        int result = 0;
        SocketLength length = sizeof(result);
        if (getsockopt(handle_, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&result), &length) != 0) {
            throw_socket_error("getsockopt", socket_error());
        }
        if (result != 0) {
            throw_socket_error("connect", result);
        }
    }

    void write(std::string_view bytes, HttpDeadline deadline)
    {
        while (!bytes.empty()) {
            wait(true, deadline);
#if defined(MSG_NOSIGNAL) && !defined(_WIN32)
            constexpr int send_flags = MSG_NOSIGNAL;
#else
            constexpr int send_flags = 0;
#endif
            const auto count = static_cast<int>(std::min<std::size_t>(bytes.size(), std::numeric_limits<int>::max()));
            const auto sent = send(handle_, bytes.data(), count, send_flags);
            if (sent < 0) {
                const int error = socket_error();
                if (socket_would_block(error) || socket_interrupted(error)) {
                    continue;
                }
                throw_socket_error("send", error);
            }
            if (sent == 0) {
                throw std::runtime_error("WebDriver connection closed during send.");
            }
            bytes.remove_prefix(static_cast<std::size_t>(sent));
        }
    }

    std::size_t read(char* buffer, int capacity, HttpDeadline deadline)
    {
        for (;;) {
            wait(false, deadline);
            const auto received = recv(handle_, buffer, capacity, 0);
            if (received >= 0) {
                return static_cast<std::size_t>(received);
            }
            const int error = socket_error();
            if (!socket_would_block(error) && !socket_interrupted(error)) {
                throw_socket_error("recv", error);
            }
        }
    }

private:
    void wait(bool writing, HttpDeadline deadline)
    {
        for (;;) {
            const auto remaining = deadline - HttpClock::now();
            if (remaining <= HttpClock::duration::zero()) {
                throw std::runtime_error("WebDriver HTTP request timed out.");
            }
            const auto milliseconds = std::chrono::ceil<std::chrono::milliseconds>(remaining).count();
            const int timeout = static_cast<int>(std::min<std::int64_t>(milliseconds, std::numeric_limits<int>::max()));
#ifdef _WIN32
            WSAPOLLFD item{handle_, static_cast<short>(writing ? POLLWRNORM : POLLRDNORM), 0};
            const int result = WSAPoll(&item, 1, timeout);
#else
            pollfd item{handle_, static_cast<short>(writing ? POLLOUT : POLLIN), 0};
            const int result = poll(&item, 1, timeout);
#endif
            if (result > 0) {
                check_deadline(deadline);
                return;
            }
            if (result < 0 && !socket_interrupted(socket_error())) {
                throw_socket_error("socket poll", socket_error());
            }
        }
    }

    NativeSocket handle_;
};

constexpr std::size_t kMaxHttpMetadataBytes = 1024 * 1024;
constexpr std::size_t kMaxHttpLineBytes = 16 * 1024;

std::string_view trim_http_whitespace(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

std::size_t parse_http_size(std::string_view text, int base)
{
    std::size_t value = 0;
    if (text.empty()) {
        throw std::runtime_error("Missing HTTP size.");
    }
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value, base);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::runtime_error("Invalid HTTP size.");
    }
    return value;
}

class HttpResponseReader {
public:
    HttpResponseReader(HttpSocket& socket, HttpDeadline deadline) : socket_(socket), deadline_(deadline) {}

    HttpResponse response()
    {
        for (;;) {
            const auto status_line = line();
            std::istringstream status_stream(status_line);
            std::string version, code;
            status_stream >> version >> code;
            if ((version != "HTTP/1.1" && version != "HTTP/1.0") || code.size() != 3) {
                throw std::runtime_error("Invalid HTTP status line.");
            }
            const auto status = static_cast<int>(parse_http_size(code, 10));
            if (status < 100 || status > 599 || status == 101) {
                throw std::runtime_error("Unsupported HTTP status.");
            }
            std::optional<std::size_t> length;
            bool chunked = false;
            for (std::string header; !(header = line()).empty();) {
                const auto colon = header.find(':');
                if (colon == 0 || colon == std::string::npos) {
                    throw std::runtime_error("Invalid HTTP header.");
                }
                const auto name = lower_ascii(header.substr(0, colon));
                const auto value = trim_http_whitespace(std::string_view(header).substr(colon + 1));
                if (name == "content-length") {
                    const auto size = parse_http_size(value, 10);
                    if (length && *length != size) {
                        throw std::runtime_error("Conflicting HTTP Content-Length.");
                    }
                    length = size;
                } else if (name == "transfer-encoding") {
                    if (chunked || lower_ascii(value) != "chunked") {
                        throw std::runtime_error("Unsupported HTTP Transfer-Encoding.");
                    }
                    chunked = true;
                }
            }
            if (chunked && length) {
                throw std::runtime_error("Conflicting HTTP response framing.");
            }
            if (status < 200) {
                continue;
            }
            HttpResponse result{status, {}};
            if (status == 204 || status == 304) {
                return result;
            }
            if (chunked) {
                for (;;) {
                    const auto chunk = line();
                    const auto count = parse_http_size(trim_http_whitespace(std::string_view(chunk).substr(0, chunk.find(';'))), 16);
                    if (count == 0) {
                        while (!line().empty()) {
                            // Consume trailer fields through their terminating empty line.
                        }
                        return result;
                    }
                    append(result.body, count);
                    if (!line().empty()) {
                        throw std::runtime_error("Invalid HTTP chunk terminator.");
                    }
                }
            }
            if (length) {
                append(result.body, *length);
            } else {
                while (fill()) {
                    append(result.body, available_.size());
                }
            }
            return result;
        }
    }

private:
    bool fill()
    {
        check_deadline(deadline_);
        if (!available_.empty()) {
            return true;
        }
        const auto size = socket_.read(buffer_.data(), static_cast<int>(buffer_.size()), deadline_);
        available_ = std::string_view(buffer_.data(), size);
        return size != 0;
    }

    std::string line()
    {
        std::string value;
        while (fill()) {
            const auto lf = available_.find('\n');
            const auto count = lf == std::string_view::npos ? available_.size() : lf + 1;
            if (count > kMaxHttpLineBytes - value.size() || count > kMaxHttpMetadataBytes - metadata_) {
                throw std::runtime_error("HTTP response metadata is too large.");
            }
            metadata_ += count;
            value.append(available_.substr(0, count));
            available_.remove_prefix(count);
            if (lf != std::string_view::npos) {
                if (!value.ends_with("\r\n")) {
                    throw std::runtime_error("Invalid HTTP line terminator.");
                }
                value.resize(value.size() - 2);
                return value;
            }
        }
        throw std::runtime_error("Truncated HTTP response metadata.");
    }

    void append(std::string& body, std::size_t count)
    {
        if (count > kMaxHttpBodyBytes - body.size()) {
            throw std::runtime_error("HTTP response body is too large.");
        }
        while (count > 0) {
            if (!fill()) {
                throw std::runtime_error("Truncated HTTP response body.");
            }
            const auto take = std::min(count, available_.size());
            body.append(available_.substr(0, take));
            available_.remove_prefix(take);
            count -= take;
        }
    }

    HttpSocket& socket_;
    HttpDeadline deadline_;
    std::array<char, 8192> buffer_{};
    std::string_view available_;
    std::size_t metadata_ = 0;
};

class HttpClient {
public:
    HttpClient(std::string host, std::uint16_t port, std::chrono::milliseconds timeout, Logger& logger,
               std::optional<std::uint32_t> expected_pid = std::nullopt)
        : host_(std::move(host)), port_(port), timeout_(timeout), logger_(logger)
    {
        if (expected_pid) {
            expected_peer_.emplace(*expected_pid);
        }
    }

    HttpResponse request(std::string_view method, std::string_view path, std::string_view body = {},
                         HttpDeadline outer_deadline = HttpDeadline::max())
    {
        const auto deadline = std::min(outer_deadline, deadline_after(timeout_));
        if (body.size() > kMaxHttpBodyBytes) {
            throw std::runtime_error("HTTP request body is too large.");
        }
        logger_.http_request(method, body.size());
        HttpSocket socket;
        socket.connect_to(host_, port_, deadline);
        if (expected_peer_) {
            verify_driver_peer(socket.get(), *expected_peer_, deadline);
        }
        const auto headers = std::string(method) + " " + std::string(path) + " HTTP/1.1\r\nHost: " + host_ + ":"
            + std::to_string(port_) + "\r\nContent-Type: application/json\r\nAccept: application/json\r\nConnection: close\r\nContent-Length: "
            + std::to_string(body.size()) + "\r\n\r\n";
        socket.write(headers, deadline);
        socket.write(body, deadline);
        auto result = HttpResponseReader(socket, deadline).response();
        check_deadline(deadline);
        logger_.http_response(result.status, result.body.size());
        return result;
    }

private:
#ifdef _WIN32
    WinsockRuntime winsock_;
#endif
    std::string host_;
    std::uint16_t port_;
    std::chrono::milliseconds timeout_;
    Logger& logger_;
    std::optional<DriverPeer> expected_peer_;
};

#ifdef _WIN32
std::uint16_t reserve_free_port()
{
    WinsockRuntime wsa;
    const auto sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        throw std::runtime_error("socket failed: " + std::to_string(WSAGetLastError()));
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;

    if (bind(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        const auto error = WSAGetLastError();
        closesocket(sock);
        throw std::runtime_error("bind failed: " + std::to_string(error));
    }

    int length = sizeof(address);
    if (getsockname(sock, reinterpret_cast<sockaddr*>(&address), &length) == SOCKET_ERROR) {
        const auto error = WSAGetLastError();
        closesocket(sock);
        throw std::runtime_error("getsockname failed: " + std::to_string(error));
    }

    const auto port = ntohs(address.sin_port);
    closesocket(sock);
    return port;
}
#else
std::uint16_t reserve_free_port()
{
    HttpSocket socket_handle;

    int reuse = 1;
    setsockopt(socket_handle.get(), SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;

    if (bind(socket_handle.get(), reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
        throw std::runtime_error("bind failed: " + posix_error_message(errno));
    }

    socklen_t length = sizeof(address);
    if (getsockname(socket_handle.get(), reinterpret_cast<sockaddr*>(&address), &length) != 0) {
        throw std::runtime_error("getsockname failed: " + posix_error_message(errno));
    }

    return ntohs(address.sin_port);
}
#endif

std::string driver_file_name(Browser browser)
{
    switch (browser) {
    case Browser::Firefox:
#ifdef _WIN32
        return "geckodriver.exe";
#else
        return "geckodriver";
#endif
    case Browser::Chrome:
#ifdef _WIN32
        return "chromedriver.exe";
#else
        return "chromedriver";
#endif
    case Browser::Edge:
#ifdef _WIN32
        return "msedgedriver.exe";
#else
        return "msedgedriver";
#endif
    }
    return "geckodriver";
}

std::optional<fs::path> environment_path(const char* name)
{
#ifdef _WIN32
    const auto wide_name = utf8_to_wide(name);
    const auto needed = GetEnvironmentVariableW(wide_name.c_str(), nullptr, 0);
    if (needed == 0) {
        return std::nullopt;
    }
    std::wstring value(needed, L'\0');
    const auto written = GetEnvironmentVariableW(wide_name.c_str(), value.data(), needed);
    if (written == 0) {
        return std::nullopt;
    }
    if (written >= needed) {
        throw std::runtime_error("Environment variable changed during driver lookup.");
    }
    value.resize(written);
    return fs::path(value);
#else
    const char* value = std::getenv(name);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (value[0] == '\0') {
        return std::nullopt;
    }
    return fs::path(value);
#endif
}

bool is_driver_file(const fs::path& path)
{
    std::error_code error;
    if (!fs::is_regular_file(path, error)) {
        return false;
    }
#ifdef _WIN32
    return true;
#else
    return access(path.c_str(), X_OK) == 0;
#endif
}

fs::path explicit_driver(const fs::path& path)
{
    const auto absolute = fs::absolute(path);
    if (!is_driver_file(absolute)) {
        throw std::runtime_error("Invalid WebDriver executable: " + path_to_utf8(absolute));
    }
    return absolute;
}

std::optional<fs::path> search_path(const std::string& file_name)
{
    const auto path_env = environment_path("PATH");
    if (!path_env) {
        return std::nullopt;
    }
    using String = fs::path::string_type;
    String directory;
#ifdef _WIN32
    constexpr auto separator = L';';
    bool quoted = false;
#else
    constexpr auto separator = ':';
#endif
    // The extra delimiter processes the last entry using the same rules.
    for (const auto ch : path_env->native() + separator) {
#ifdef _WIN32
        if (ch == L'"') {
            quoted = !quoted;
            continue;
        }
        if (quoted || ch != separator) {
#else
        if (ch != separator) {
#endif
            directory.push_back(ch);
            continue;
        }
        const fs::path base(directory);
        directory.clear();
        if (base.is_absolute()) {
            const auto candidate = base / file_name;
            if (is_driver_file(candidate)) {
                return candidate;
            }
        }
    }
    return std::nullopt;
}

fs::path resolve_driver_executable(Browser browser, const fs::path& configured)
{
    if (!configured.empty()) {
        return explicit_driver(configured);
    }

    const std::vector<const char*> env_names = [&] {
        switch (browser) {
        case Browser::Firefox:
            return std::vector<const char*>{"GECKODRIVER", "WEBDRIVER_FIREFOX_DRIVER"};
        case Browser::Chrome:
            return std::vector<const char*>{"CHROMEDRIVER", "WEBDRIVER_CHROME_DRIVER"};
        case Browser::Edge:
            return std::vector<const char*>{"MSEDGEDRIVER", "WEBDRIVER_EDGE_DRIVER"};
        }
        return std::vector<const char*>{};
    }();

    for (const auto* name : env_names) {
        if (const auto value = environment_path(name)) {
            return explicit_driver(*value);
        }
    }

    const auto file_name = driver_file_name(browser);
    if (const auto found = search_path(file_name)) {
        return *found;
    }

    throw std::runtime_error(
        "WebDriver executable was not found. Set ServiceOptions::driver_executable "
        "or install " + file_name + " in an absolute directory on PATH.");
}

#ifdef _WIN32
std::wstring quote_argument(std::wstring_view value)
{
    std::wstring result = L"\"";
    std::size_t backslashes = 0;
    for (const auto ch : value) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            result.append(backslashes * 2 + 1, L'\\');
            result.push_back(ch);
            backslashes = 0;
        } else {
            result.append(backslashes, L'\\');
            result.push_back(ch);
            backslashes = 0;
        }
    }
    result.append(backslashes * 2, L'\\');
    result.push_back(L'"');
    return result;
}

class DriverService {
public:
    DriverService(const ServiceOptions& options, Browser browser, bool keep_alive, Logger& logger)
        : options_(options),
          browser_(browser),
          keep_alive_(keep_alive),
          logger_(logger)
    {
    }

    ~DriverService()
    {
        stop();
    }

    DriverService(const DriverService&) = delete;
    DriverService& operator=(const DriverService&) = delete;

    void start()
    {
        if (started_) {
            return;
        }
        executable_ = resolve_driver_executable(browser_, options_.driver_executable);
        port_ = options_.port == 0 ? reserve_free_port() : options_.port;

        std::vector<std::wstring> arguments;
        switch (browser_) {
        case Browser::Firefox:
            arguments.push_back(L"--port");
            arguments.push_back(std::to_wstring(port_));
            break;
        case Browser::Chrome:
        case Browser::Edge:
            arguments.push_back(L"--port=" + std::to_wstring(port_));
            break;
        }
        for (const auto& item : options_.arguments) {
            arguments.push_back(utf8_to_wide(item));
        }

        std::wstring command_line = quote_argument(executable_.wstring());
        for (const auto& argument : arguments) {
            command_line.push_back(L' ');
            command_line += quote_argument(argument);
        }

        SECURITY_ATTRIBUTES security_attributes{};
        security_attributes.nLength = sizeof(security_attributes);
        security_attributes.bInheritHandle = TRUE;

        input_handle_ = CreateFileW(
            L"NUL",
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            &security_attributes,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr);
        if (input_handle_ == INVALID_HANDLE_VALUE) {
            throw std::runtime_error("Failed to open NUL for driver input: " + win32_error_message(GetLastError()));
        }

        if (!options_.log_path.empty()) {
            auto file = detail::open_log(options_.log_path);
            if (!SetHandleInformation(file.get(), HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)) {
                throw std::runtime_error("Cannot redirect driver output to its log.");
            }
            log_handle_ = file.release();
        } else {
            log_handle_ = CreateFileW(
                L"NUL",
                GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                &security_attributes,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL,
                nullptr);
            if (log_handle_ == INVALID_HANDLE_VALUE) {
                throw std::runtime_error("Failed to open NUL for driver output: " + win32_error_message(GetLastError()));
            }
        }

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags |= STARTF_USESTDHANDLES;
        startup.hStdOutput = log_handle_;
        startup.hStdError = log_handle_;
        startup.hStdInput = input_handle_;

        std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
        mutable_command.push_back(L'\0');

        logger_.log("Starting WebDriver service.");
        if (!CreateProcessW(
                executable_.c_str(),
                mutable_command.data(),
                nullptr,
                nullptr,
                TRUE,
                CREATE_NO_WINDOW,
                nullptr,
                nullptr,
                &startup,
                &process_info_)) {
            throw std::runtime_error("CreateProcessW failed: " + win32_error_message(GetLastError()));
        }
        started_ = true;
    }

    void stop() noexcept
    {
        if (!started_) {
            close_log_handle();
            return;
        }

        if (process_info_.hProcess != nullptr) {
            const auto wait_ms = keep_alive_ ? 0 : static_cast<DWORD>(kDriverShutdownGracePeriod.count());
            const auto wait_result = WaitForSingleObject(process_info_.hProcess, wait_ms);
            if (!keep_alive_ && wait_result == WAIT_TIMEOUT) {
                TerminateProcess(process_info_.hProcess, 0);
                WaitForSingleObject(process_info_.hProcess, static_cast<DWORD>(kDriverShutdownGracePeriod.count()));
            }
        }

        if (process_info_.hThread != nullptr) {
            CloseHandle(process_info_.hThread);
            process_info_.hThread = nullptr;
        }
        if (process_info_.hProcess != nullptr) {
            CloseHandle(process_info_.hProcess);
            process_info_.hProcess = nullptr;
        }
        close_log_handle();
        started_ = false;
    }

    std::uint16_t port() const noexcept
    {
        return port_;
    }

    std::uint32_t process_id() const noexcept { return process_info_.dwProcessId; }

private:
    void close_log_handle() noexcept
    {
        if (log_handle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(log_handle_);
            log_handle_ = INVALID_HANDLE_VALUE;
        }
        if (input_handle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(input_handle_);
            input_handle_ = INVALID_HANDLE_VALUE;
        }
    }

    ServiceOptions options_;
    Browser browser_ = Browser::Firefox;
    bool keep_alive_ = false;
    Logger& logger_;
    fs::path executable_;
    std::uint16_t port_ = 0;
    PROCESS_INFORMATION process_info_{};
    HANDLE log_handle_ = INVALID_HANDLE_VALUE;
    HANDLE input_handle_ = INVALID_HANDLE_VALUE;
    bool started_ = false;
};
#else
class DriverService {
public:
    DriverService(const ServiceOptions& options, Browser browser, bool keep_alive, Logger& logger)
        : options_(options),
          browser_(browser),
          keep_alive_(keep_alive),
          logger_(logger)
    {
    }

    ~DriverService()
    {
        stop();
    }

    DriverService(const DriverService&) = delete;
    DriverService& operator=(const DriverService&) = delete;

    void start()
    {
        if (started_) {
            return;
        }

        executable_ = resolve_driver_executable(browser_, options_.driver_executable);
        port_ = options_.port == 0 ? reserve_free_port() : options_.port;

        std::vector<std::string> arguments;
        arguments.push_back(path_to_utf8(executable_));
        switch (browser_) {
        case Browser::Firefox:
            arguments.push_back("--port");
            arguments.push_back(std::to_string(port_));
            break;
        case Browser::Chrome:
        case Browser::Edge:
            arguments.push_back("--port=" + std::to_string(port_));
            break;
        }
        for (const auto& item : options_.arguments) {
            arguments.push_back(item);
        }

        auto output = options_.log_path.empty()
            ? detail::LogFile(open("/dev/null", O_WRONLY | O_CLOEXEC))
            : detail::open_log(options_.log_path);
        if (output.get() < 0) throw std::runtime_error("Cannot redirect driver output.");
        std::vector<char*> argv;
        argv.reserve(arguments.size() + 1);
        for (auto& argument : arguments) {
            argv.push_back(argument.data());
        }
        argv.push_back(nullptr);

        logger_.log("Starting WebDriver service.");
        pid_ = fork();
        if (pid_ < 0) {
            throw std::runtime_error("fork failed: " + posix_error_message(errno));
        }

        if (pid_ == 0) {
            // The host may have closed one or more standard descriptors.
            const int log_fd = output.get() > STDERR_FILENO
                ? output.get() : fcntl(output.get(), F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
            const int input_fd = open("/dev/null", O_RDONLY);
            if (log_fd < 0 || input_fd < 0 || dup2(input_fd, STDIN_FILENO) < 0 ||
                dup2(log_fd, STDOUT_FILENO) < 0 || dup2(log_fd, STDERR_FILENO) < 0) {
                _exit(127);
            }
            if (input_fd > STDERR_FILENO) {
                close(input_fd);
            }
            execv(argv[0], argv.data());
            _exit(127);
        }

        started_ = true;
    }

    void stop() noexcept
    {
        if (!started_) {
            return;
        }

        if (pid_ > 0) {
            int status = 0;
            if (waitpid(pid_, &status, WNOHANG) == 0 && !keep_alive_) {
                kill(pid_, SIGTERM);
                const auto deadline = std::chrono::steady_clock::now() + kDriverShutdownGracePeriod;
                while (std::chrono::steady_clock::now() < deadline) {
                    if (waitpid(pid_, &status, WNOHANG) == pid_) {
                        pid_ = -1;
                        break;
                    }
                    std::this_thread::sleep_for(50ms);
                }
                if (pid_ > 0) {
                    kill(pid_, SIGKILL);
                    waitpid(pid_, &status, 0);
                }
            }
        }

        pid_ = -1;
        started_ = false;
    }

    std::uint16_t port() const noexcept
    {
        return port_;
    }

    std::uint32_t process_id() const noexcept { return static_cast<std::uint32_t>(pid_); }

private:
    ServiceOptions options_;
    Browser browser_ = Browser::Firefox;
    bool keep_alive_ = false;
    Logger& logger_;
    fs::path executable_;
    std::uint16_t port_ = 0;
    pid_t pid_ = -1;
    bool started_ = false;
};
#endif

Json parse_body_or_null(const std::string& body)
{
    if (body.empty()) {
        return Json(nullptr);
    }
    return JsonParser(body).parse();
}

std::string json_string_at(const Json& json, std::initializer_list<std::string_view> path)
{
    const Json* cursor = &json;
    for (const auto key : path) {
        cursor = cursor->find(key);
        if (cursor == nullptr) {
            return {};
        }
    }
    if (!cursor->is_string()) {
        return {};
    }
    return cursor->as_string();
}

std::string webdriver_error_message(const Json& body, int status, std::string_view method, std::string_view path)
{
    auto message = json_string_at(body, {"value", "message"});
    if (message.empty()) {
        message = json_string_at(body, {"message"});
    }
    auto error = json_string_at(body, {"value", "error"});
    if (!error.empty()) {
        message = error + (message.empty() ? "" : ": " + message);
    }
    if (message.empty()) {
        message = "WebDriver request failed.";
    }
    return std::string(method) + " " + std::string(path) + " returned HTTP " + std::to_string(status) + ": " + message;
}

Json make_options(BrowserOptions options)
{
    auto args = std::move(options.arguments);
    if (options.headless) {
        switch (options.browser) {
        case Browser::Firefox:
            args.push_back("-headless");
            break;
        case Browser::Chrome:
        case Browser::Edge:
            args.push_back("--headless=new");
            break;
        }
    }

    Json result = Json::object({{"args", Json::array(args)}});
    if (!options.browser_binary.empty()) {
        result["binary"] = path_to_utf8(options.browser_binary);
    }
    return result;
}

Json make_new_session_payload(const BrowserOptions& options)
{
    Json always_match = Json::object({{"browserName", to_string(options.browser)}});
    switch (options.browser) {
    case Browser::Firefox:
        always_match["moz:firefoxOptions"] = make_options(options);
        break;
    case Browser::Chrome:
        always_match["goog:chromeOptions"] = make_options(options);
        break;
    case Browser::Edge:
        always_match["ms:edgeOptions"] = make_options(options);
        break;
    }
    return Json::object({
        {"capabilities", Json::object({
            {"alwaysMatch", always_match}
        })}
    });
}

std::pair<std::string, std::string> protocol_locator(const By& by)
{
    switch (by.strategy) {
    case LocatorStrategy::Id:
        return {"css selector", "#" + css_escape_identifier(by.value)};
    case LocatorStrategy::Name:
        return {"css selector", "[name=" + css_string_literal(by.value) + "]"};
    case LocatorStrategy::CssSelector:
        return {"css selector", by.value};
    case LocatorStrategy::XPath:
        return {"xpath", by.value};
    case LocatorStrategy::LinkText:
        return {"link text", by.value};
    case LocatorStrategy::PartialLinkText:
        return {"partial link text", by.value};
    case LocatorStrategy::TagName:
        return {"tag name", by.value};
    }
    return {"css selector", by.value};
}

std::string element_id_from_json(const Json& value)
{
    auto id = json_string_at(value, {kW3cElementKey});
    if (id.empty()) {
        id = json_string_at(value, {"ELEMENT"});
    }
    if (id.empty()) {
        throw std::runtime_error("WebDriver response did not contain an element id.");
    }
    return id;
}

} // namespace

std::string to_string(Browser browser)
{
    switch (browser) {
    case Browser::Firefox: return "firefox";
    case Browser::Chrome: return "chrome";
    case Browser::Edge: return "MicrosoftEdge";
    }
    return "firefox";
}

Browser browser_from_string(std::string_view value)
{
    const auto normalized = lower_ascii(value);
    if (normalized == "firefox" || normalized == "ff") {
        return Browser::Firefox;
    }
    if (normalized == "chrome" || normalized == "google-chrome") {
        return Browser::Chrome;
    }
    if (normalized == "edge" || normalized == "msedge" || normalized == "microsoftedge") {
        return Browser::Edge;
    }
    throw std::invalid_argument("Unknown browser: " + std::string(value));
}

By By::id(std::string value) { return By{LocatorStrategy::Id, std::move(value)}; }
By By::name(std::string value) { return By{LocatorStrategy::Name, std::move(value)}; }
By By::css_selector(std::string value) { return By{LocatorStrategy::CssSelector, std::move(value)}; }
By By::xpath(std::string value) { return By{LocatorStrategy::XPath, std::move(value)}; }
By By::link_text(std::string value) { return By{LocatorStrategy::LinkText, std::move(value)}; }
By By::partial_link_text(std::string value) { return By{LocatorStrategy::PartialLinkText, std::move(value)}; }
By By::tag_name(std::string value) { return By{LocatorStrategy::TagName, std::move(value)}; }

WebDriverError::WebDriverError(
    std::string message,
    int http_status,
    std::string method,
    std::string path,
    std::string response_body)
    : std::runtime_error(std::move(message)),
      http_status_(http_status),
      method_(std::move(method)),
      path_(std::move(path)),
      response_body_(std::move(response_body))
{
}

int WebDriverError::http_status() const noexcept { return http_status_; }
const std::string& WebDriverError::method() const noexcept { return method_; }
const std::string& WebDriverError::path() const noexcept { return path_; }
const std::string& WebDriverError::response_body() const noexcept { return response_body_; }

WebElement::WebElement(WebDriver* driver, std::string element_id)
    : driver_(driver), id_(std::move(element_id))
{
}

const std::string& WebElement::id() const noexcept { return id_; }

std::string WebElement::text()
{
    if (driver_ == nullptr) {
        throw std::logic_error("WebElement is not attached to a WebDriver.");
    }
    return driver_->element_text(id_);
}

std::string WebElement::attribute(std::string_view name)
{
    if (driver_ == nullptr) {
        throw std::logic_error("WebElement is not attached to a WebDriver.");
    }
    return driver_->element_attribute(id_, name);
}

void WebElement::click()
{
    if (driver_ == nullptr) {
        throw std::logic_error("WebElement is not attached to a WebDriver.");
    }
    driver_->element_click(id_);
}

void WebElement::clear()
{
    if (driver_ == nullptr) {
        throw std::logic_error("WebElement is not attached to a WebDriver.");
    }
    driver_->element_clear(id_);
}

void WebElement::send_keys(std::string_view text)
{
    if (driver_ == nullptr) {
        throw std::logic_error("WebElement is not attached to a WebDriver.");
    }
    driver_->element_send_keys(id_, text);
}

class WebDriver::Impl {
public:
    explicit Impl(WebDriverConfig config)
        : config_(std::move(config)),
          logger_(config_.debug)
    {
        std::uint16_t port = config_.service.port;
        if (config_.service.auto_start) {
            service_ = std::make_unique<DriverService>(
                config_.service,
                config_.browser.browser,
                config_.debug.keep_driver_alive,
                logger_);
            service_->start();
            port = service_->port();
        }
        if (port == 0) {
            throw std::runtime_error("ServiceOptions::port must be set when auto_start is false.");
        }

        const auto peer_pid = service_ ? std::optional(service_->process_id()) : std::nullopt;
        http_ = std::make_unique<HttpClient>("127.0.0.1", port, config_.http_timeout, logger_, peer_pid);
        wait_until_ready();
        create_session();
    }

    ~Impl() noexcept
    {
        try {
            quit();
        } catch (const std::exception&) {
            logger_.log("WebDriver shutdown failed.");
        }
    }

    void get(std::string_view url)
    {
        command("POST", session_path("/url"), Json::object({{"url", std::string(url)}}));
    }

    std::string current_url()
    {
        const auto response = command("GET", session_path("/url"));
        return json_string_at(response, {"value"});
    }

    std::string title()
    {
        const auto response = command("GET", session_path("/title"));
        return json_string_at(response, {"value"});
    }

    WebElement find_element(WebDriver* owner, const By& by)
    {
        const auto [using_value, locator_value] = protocol_locator(by);
        const auto response = command(
            "POST",
            session_path("/element"),
            Json::object({{"using", using_value}, {"value", locator_value}}));
        const auto* value = response.find("value");
        if (value == nullptr) {
            throw std::runtime_error("WebDriver response did not contain a value object.");
        }
        return WebElement(owner, element_id_from_json(*value));
    }

    std::vector<WebElement> find_elements(WebDriver* owner, const By& by)
    {
        const auto [using_value, locator_value] = protocol_locator(by);
        const auto response = command(
            "POST",
            session_path("/elements"),
            Json::object({{"using", using_value}, {"value", locator_value}}));

        const auto* value = response.find("value");
        if (value == nullptr || !value->is_array()) {
            throw std::runtime_error("WebDriver response did not contain an element array.");
        }

        std::vector<WebElement> elements;
        for (const auto& item : value->as_array()) {
            elements.push_back(WebElement(owner, element_id_from_json(item)));
        }
        return elements;
    }

    std::vector<std::string> execute_script_strings(std::string_view script)
    {
        const auto response = command(
            "POST",
            session_path("/execute/sync"),
            Json::object({
                {"script", std::string(script)},
                {"args", Json::array({})}
            }));

        const auto* value = response.find("value");
        if (value == nullptr || !value->is_array()) {
            throw std::runtime_error("WebDriver script response did not contain a string array.");
        }

        std::vector<std::string> result;
        for (const auto& item : value->as_array()) {
            if (!item.is_string()) {
                throw std::runtime_error("WebDriver script response contained a non-string value.");
            }
            result.push_back(item.as_string());
        }
        return result;
    }

    std::string element_text(const std::string& element_id)
    {
        const auto response = command("GET", element_path(element_id, "/text"));
        return json_string_at(response, {"value"});
    }

    std::string element_attribute(const std::string& element_id, std::string_view name)
    {
        const auto response = command("GET", element_path(element_id, "/attribute/" + percent_encode_path_segment(name)));
        return json_string_at(response, {"value"});
    }

    void element_click(const std::string& element_id)
    {
        command("POST", element_path(element_id, "/click"), Json::object({}));
    }

    void element_clear(const std::string& element_id)
    {
        command("POST", element_path(element_id, "/clear"), Json::object({}));
    }

    void element_send_keys(const std::string& element_id, std::string_view text)
    {
        command("POST", element_path(element_id, "/value"), Json::object({{"text", std::string(text)}}));
    }

    void set_implicit_wait(std::chrono::milliseconds timeout)
    {
        command("POST", session_path("/timeouts"), Json::object({{"implicit", static_cast<std::int64_t>(timeout.count())}}));
    }

    void quit()
    {
        if (!session_active_) {
            return;
        }
        try {
            command("DELETE", session_path(""));
        } catch (...) {
            session_active_ = false;
            throw;
        }
        session_active_ = false;
    }

    bool active() const noexcept
    {
        return session_active_;
    }

private:
    void wait_until_ready()
    {
        const auto deadline = deadline_after(config_.service.startup_timeout);
        std::string last_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                const auto response = http_->request("GET", "/status", {}, deadline);
                if (response.status == 200) {
                    const auto parsed = parse_body_or_null(response.body);
                    const auto* value = parsed.find("value");
                    const auto* ready = value ? value->find("ready") : nullptr;
                    if (ready && ready->is_true()) {
                        check_deadline(deadline);
                        logger_.log("WebDriver service is ready.");
                        return;
                    }
                }
                last_error = "HTTP status " + std::to_string(response.status);
            } catch (const std::exception& error) {
                last_error = error.what();
            }
            std::this_thread::sleep_until(std::min(deadline, HttpClock::now() + 200ms));
        }
        throw std::runtime_error("Timed out waiting for WebDriver service. Last error: " + last_error);
    }

    void create_session()
    {
        const auto response = command("POST", "/session", make_new_session_payload(config_.browser));
        session_id_ = json_string_at(response, {"value", "sessionId"});
        if (session_id_.empty()) {
            session_id_ = json_string_at(response, {"sessionId"});
        }
        if (session_id_.empty()) {
            throw std::runtime_error("New session response did not contain sessionId.");
        }
        session_active_ = true;
        logger_.log("Created WebDriver session.");
    }

    Json command(std::string_view method, std::string_view path, const Json& payload = Json(nullptr))
    {
        const auto body = payload.is_null() ? std::string{} : payload.dump();
        const auto response = http_->request(method, path, body);
        Json parsed = Json(nullptr);
        try {
            parsed = parse_body_or_null(response.body);
        } catch (const std::exception& error) {
            throw WebDriverError(
                std::string("Failed to parse WebDriver JSON response: ") + error.what(),
                response.status,
                std::string(method),
                std::string(path),
                response.body);
        }

        if (response.status < 200 || response.status >= 300) {
            throw WebDriverError(
                webdriver_error_message(parsed, response.status, method, path),
                response.status,
                std::string(method),
                std::string(path),
                response.body);
        }
        return parsed;
    }

    std::string session_path(std::string_view suffix) const
    {
        return "/session/" + percent_encode_path_segment(session_id_) + std::string(suffix);
    }

    std::string element_path(const std::string& element_id, std::string_view suffix) const
    {
        return session_path("/element/" + percent_encode_path_segment(element_id) + std::string(suffix));
    }

    WebDriverConfig config_;
    Logger logger_;
    std::unique_ptr<DriverService> service_;
    std::unique_ptr<HttpClient> http_;
    std::string session_id_;
    bool session_active_ = false;
};

WebDriver::WebDriver(WebDriverConfig config)
    : impl_(std::make_unique<Impl>(std::move(config)))
{
}

WebDriver::~WebDriver() noexcept = default;

WebDriver::WebDriver(WebDriver&& other) noexcept = default;
WebDriver& WebDriver::operator=(WebDriver&& other) noexcept = default;

WebDriver WebDriver::firefox(bool headless)
{
    WebDriverConfig config;
    config.browser.browser = Browser::Firefox;
    config.browser.headless = headless;
    return WebDriver(std::move(config));
}

WebDriver WebDriver::chrome(bool headless)
{
    WebDriverConfig config;
    config.browser.browser = Browser::Chrome;
    config.browser.headless = headless;
    return WebDriver(std::move(config));
}

WebDriver WebDriver::edge(bool headless)
{
    WebDriverConfig config;
    config.browser.browser = Browser::Edge;
    config.browser.headless = headless;
    return WebDriver(std::move(config));
}

void WebDriver::get(std::string_view url) { impl_->get(url); }
std::string WebDriver::current_url() { return impl_->current_url(); }
std::string WebDriver::title() { return impl_->title(); }
WebElement WebDriver::find_element(const By& by) { return impl_->find_element(this, by); }
std::vector<WebElement> WebDriver::find_elements(const By& by) { return impl_->find_elements(this, by); }
std::vector<std::string> WebDriver::execute_script_strings(std::string_view script) { return impl_->execute_script_strings(script); }
void WebDriver::set_implicit_wait(std::chrono::milliseconds timeout) { impl_->set_implicit_wait(timeout); }
void WebDriver::quit() { impl_->quit(); }
bool WebDriver::active() const noexcept { return impl_ != nullptr && impl_->active(); }
std::string WebDriver::element_text(const std::string& element_id) { return impl_->element_text(element_id); }
std::string WebDriver::element_attribute(const std::string& element_id, std::string_view name) { return impl_->element_attribute(element_id, name); }
void WebDriver::element_click(const std::string& element_id) { impl_->element_click(element_id); }
void WebDriver::element_clear(const std::string& element_id) { impl_->element_clear(element_id); }
void WebDriver::element_send_keys(const std::string& element_id, std::string_view text) { impl_->element_send_keys(element_id, text); }

} // namespace cppwebdriver
