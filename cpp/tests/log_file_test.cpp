#include "../src/log_file.hpp"

#include <chrono>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using cppwebdriver::detail::open_log;

static bool rejected(const fs::path& path) {
    try {
        auto file = open_log(path);
        return false;
    } catch (const std::exception&) {
        return true;
    }
}

int main() {
#ifdef _WIN32
    using cppwebdriver::detail::local_drive_type;
    if (local_drive_type(DRIVE_REMOTE) || local_drive_type(DRIVE_UNKNOWN) ||
        !local_drive_type(DRIVE_FIXED) || !local_drive_type(DRIVE_REMOVABLE) ||
        !local_drive_type(DRIVE_RAMDISK)) return 1;
#endif
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("cppwebdriver-log-" + std::to_string(stamp));
    try {
        if (!fs::create_directory(dir)) return 1;
        const auto path = dir / "logs" / "driver.log";
        open_log(path).write_line("first\n");
        open_log(path).write_line("second\n");
        const auto alias = dir / "alias.log";
        fs::create_hard_link(path, alias);
        if (!rejected(path) || !rejected(alias)) throw std::runtime_error("Log accepted a hard link.");
        fs::remove(alias);
#ifdef _WIN32
        {
            cppwebdriver::detail::LogFile held(CreateFileW(path.parent_path().c_str(), DELETE,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                FILE_FLAG_BACKUP_SEMANTICS, nullptr));
            const auto pending = path.parent_path() / "pending.log";
            if (held.get() == INVALID_HANDLE_VALUE || !rejected(pending) || fs::exists(pending))
                throw std::runtime_error("Log creation did not require a stable parent.");
        }
#else
        const auto link = dir / "directory-link";
        fs::create_directory_symlink(path.parent_path(), link);
        if (!rejected(link / "other.log") || fs::exists(path.parent_path() / "other.log"))
            throw std::runtime_error("Log followed a directory link.");
        fs::create_symlink(path, alias);
        if (!rejected(alias)) throw std::runtime_error("Log accepted a symbolic link.");
        fs::permissions(path.parent_path(), fs::perms::all);
        if (!rejected(path)) throw std::runtime_error("Log accepted a writable parent.");
#endif
        std::ifstream input(path, std::ios::binary);
        const std::string contents{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        input.close();
        if (contents != "first\nsecond\n") throw std::runtime_error("Unexpected log contents.");
        fs::remove_all(dir);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
