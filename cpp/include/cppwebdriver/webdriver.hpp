#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace cppwebdriver {

enum class Browser {
    Firefox,
    Chrome,
    Edge
};

enum class LocatorStrategy {
    Id,
    Name,
    CssSelector,
    XPath,
    LinkText,
    PartialLinkText,
    TagName
};

std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);

struct By {
    LocatorStrategy strategy;
    std::string value;

    static By id(std::string value);
    static By name(std::string value);
    static By css_selector(std::string value);
    static By xpath(std::string value);
    static By link_text(std::string value);
    static By partial_link_text(std::string value);
    static By tag_name(std::string value);
};

struct BrowserOptions {
    Browser browser = Browser::Firefox;
    bool headless = true;
    std::filesystem::path browser_binary;
    std::vector<std::string> arguments;
};

struct ServiceOptions {
    bool auto_start = true;
    std::filesystem::path driver_executable;
    std::uint16_t port = 0;
    std::filesystem::path log_path;
    std::vector<std::string> arguments;
    std::chrono::milliseconds startup_timeout = std::chrono::seconds(15);
};

struct DebugOptions {
    bool enabled = false;
    bool dump_http = false;
    bool keep_driver_alive = false;
    std::filesystem::path log_path;
};

struct WebDriverConfig {
    BrowserOptions browser;
    ServiceOptions service;
    DebugOptions debug;
    std::chrono::milliseconds http_timeout = std::chrono::seconds(30);
};

class WebDriverError : public std::runtime_error {
public:
    WebDriverError(
        std::string message,
        int http_status,
        std::string method,
        std::string path,
        std::string response_body);

    int http_status() const noexcept;
    const std::string& method() const noexcept;
    const std::string& path() const noexcept;
    const std::string& response_body() const noexcept;

private:
    int http_status_;
    std::string method_;
    std::string path_;
    std::string response_body_;
};

class WebDriver;

class WebElement {
public:
    WebElement() = default;

    const std::string& id() const noexcept;
    std::string text();
    std::string attribute(std::string_view name);
    void click();
    void clear();
    void send_keys(std::string_view text);

private:
    friend class WebDriver;

    WebElement(WebDriver* driver, std::string element_id);

    WebDriver* driver_ = nullptr;
    std::string id_;
};

class WebDriver {
public:
    explicit WebDriver(WebDriverConfig config = {});
    ~WebDriver() noexcept;

    WebDriver(WebDriver&& other) noexcept;
    WebDriver& operator=(WebDriver&& other) noexcept;

    WebDriver(const WebDriver&) = delete;
    WebDriver& operator=(const WebDriver&) = delete;

    static WebDriver firefox(bool headless = true);
    static WebDriver chrome(bool headless = true);
    static WebDriver edge(bool headless = true);

    void get(std::string_view url);
    std::string current_url();
    std::string title();

    WebElement find_element(const By& by);
    std::vector<WebElement> find_elements(const By& by);
    std::vector<std::string> execute_script_strings(std::string_view script);

    void set_implicit_wait(std::chrono::milliseconds timeout);
    void quit();
    bool active() const noexcept;

private:
    friend class WebElement;

    class Impl;
    std::unique_ptr<Impl> impl_;

    std::string element_text(const std::string& element_id);
    std::string element_attribute(const std::string& element_id, std::string_view name);
    void element_click(const std::string& element_id);
    void element_clear(const std::string& element_id);
    void element_send_keys(const std::string& element_id, std::string_view text);
};

} // namespace cppwebdriver
