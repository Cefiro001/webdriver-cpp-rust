# cppwebdriver API Reference

Languages: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | English | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Header:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

Namespace:

```cpp
namespace cppwebdriver
```

This document lists the public API visible to users who include `webdriver.hpp`.

## Quick Start

```cpp
#include "cppwebdriver/webdriver.hpp"

#include <iostream>

int main()
{
    cppwebdriver::WebDriver driver = cppwebdriver::WebDriver::firefox(true);
    driver.get("https://example.com/");

    auto heading = driver.find_element(cppwebdriver::By::css_selector("h1"));
    std::cout << driver.title() << "\n";
    std::cout << heading.text() << "\n";

    driver.quit();
}
```

## enum Browser

```cpp
enum class Browser {
    Firefox,
    Chrome,
    Edge
};
```

Browser type used for the WebDriver session.

| Value | Description |
| --- | --- |
| `Firefox` | Uses Firefox with geckodriver. |
| `Chrome` | Uses Google Chrome with chromedriver. |
| `Edge` | Uses Microsoft Edge with msedgedriver. |

## enum LocatorStrategy

```cpp
enum class LocatorStrategy {
    Id,
    Name,
    CssSelector,
    XPath,
    LinkText,
    PartialLinkText,
    TagName
};
```

Element lookup strategy. Most code should use the `By` factory functions instead of constructing this enum directly.

## Browser Conversion Functions

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

- `to_string` returns the WebDriver capability name: `firefox`, `chrome`, or `MicrosoftEdge`.
- `browser_from_string` accepts `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, and `microsoftedge`.
- `browser_from_string` throws `std::invalid_argument` for unsupported names.

## struct By

```cpp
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
```

Search condition passed to `find_element` and `find_elements`.

| Function | Description |
| --- | --- |
| `By::id(value)` | Finds by the HTML `id` attribute. |
| `By::name(value)` | Finds by the HTML `name` attribute. |
| `By::css_selector(value)` | Finds by CSS selector. |
| `By::xpath(value)` | Finds by XPath. |
| `By::link_text(value)` | Finds links by exact text. |
| `By::partial_link_text(value)` | Finds links by partial text. |
| `By::tag_name(value)` | Finds by HTML tag name. |

## struct BrowserOptions

```cpp
struct BrowserOptions {
    Browser browser = Browser::Firefox;
    bool headless = true;
    std::filesystem::path browser_binary;
    std::vector<std::string> arguments;
};
```

| Field | Default | Description |
| --- | --- | --- |
| `browser` | `Browser::Firefox` | Browser to launch. |
| `headless` | `true` | Runs the browser without a visible window when true. |
| `browser_binary` | empty | Explicit browser executable path. |
| `arguments` | empty | Extra browser startup arguments. |

## struct ServiceOptions

```cpp
struct ServiceOptions {
    bool auto_start = true;
    std::filesystem::path driver_executable;
    std::uint16_t port = 0;
    std::filesystem::path log_path;
    std::vector<std::string> arguments;
    std::chrono::milliseconds startup_timeout = std::chrono::seconds(15);
};
```

| Field | Default | Description |
| --- | --- | --- |
| `auto_start` | `true` | Starts the WebDriver service automatically. |
| `driver_executable` | empty | Explicit driver executable path. |
| `port` | `0` | Uses an automatically selected free port when set to `0`. |
| `log_path` | empty | Destination for service stdout/stderr logs. |
| `arguments` | empty | Extra arguments passed to the driver service. |
| `startup_timeout` | `15 seconds` | Maximum time to wait for service startup. |

If `auto_start` is `false`, set `port` to an already running WebDriver service.

## struct DebugOptions

```cpp
struct DebugOptions {
    bool enabled = false;
    bool dump_http = false;
    bool keep_driver_alive = false;
    std::filesystem::path log_path;
};
```

| Field | Default | Description |
| --- | --- | --- |
| `enabled` | `false` | Enables debug logging. |
| `dump_http` | `false` | Logs WebDriver HTTP requests and responses. |
| `keep_driver_alive` | `false` | Avoids forcing the driver process to stop on shutdown. |
| `log_path` | empty | HTTP log path. Uses `webdriver-http.log` when empty. |

## struct WebDriverConfig

```cpp
struct WebDriverConfig {
    BrowserOptions browser;
    ServiceOptions service;
    DebugOptions debug;
    std::chrono::milliseconds http_timeout = std::chrono::seconds(30);
};
```

Top-level configuration for `WebDriver`.

## class WebDriverError

```cpp
class WebDriverError : public std::runtime_error
```

Exception thrown when the WebDriver HTTP API returns an error or when a related request fails.

| Member | Description |
| --- | --- |
| `http_status()` | HTTP status code. |
| `method()` | HTTP method that failed. |
| `path()` | WebDriver API path that failed. |
| `response_body()` | Raw response body from the WebDriver service. |

## class WebElement

```cpp
class WebElement
```

Represents one DOM element returned from `WebDriver::find_element` or `WebDriver::find_elements`.

| Member | Description |
| --- | --- |
| `id()` | Returns the internal WebDriver element id. |
| `text()` | Returns visible text as a UTF-8 string. |
| `attribute(name)` | Returns an attribute value. |
| `click()` | Clicks the element. |
| `clear()` | Clears an input element. |
| `send_keys(text)` | Sends UTF-8 text to an input element. |

Calling element operations on a default-constructed empty `WebElement` throws `std::logic_error`.

## class WebDriver

```cpp
class WebDriver
```

Owns a browser session and provides navigation, lookup, script execution, and shutdown operations. `WebDriver` is movable but not copyable.

| Member | Description |
| --- | --- |
| `WebDriver(config)` | Starts a WebDriver service when configured and creates a browser session. |
| `~WebDriver()` | Attempts cleanup if the session is still active. |
| `firefox(headless)` | Creates a Firefox session. |
| `chrome(headless)` | Creates a Chrome session. |
| `edge(headless)` | Creates an Edge session. |
| `get(url)` | Navigates to a URL. |
| `current_url()` | Returns the current page URL. |
| `title()` | Returns the current page title. |
| `find_element(by)` | Returns the first matching element. |
| `find_elements(by)` | Returns all matching elements. |
| `execute_script_strings(script)` | Executes JavaScript and converts a `string[]` result to `std::vector<std::string>`. |
| `set_implicit_wait(timeout)` | Sets the implicit wait duration. |
| `quit()` | Ends the browser session. Safe to call more than once. |
| `active()` | Returns whether the session is active. |

## Driver Discovery

Driver executables are searched in this order:

1. `ServiceOptions::driver_executable`
2. Environment variables
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Current working directory
4. `./drivers`
5. `PATH`

## Error Handling

```cpp
try {
    cppwebdriver::WebDriver driver = cppwebdriver::WebDriver::firefox();
    driver.get("https://example.com/");
    driver.quit();
} catch (const cppwebdriver::WebDriverError& error) {
    std::cerr << error.what() << "\n";
    std::cerr << "HTTP status: " << error.http_status() << "\n";
    std::cerr << "Method: " << error.method() << "\n";
    std::cerr << "Path: " << error.path() << "\n";
    std::cerr << "Body: " << error.response_body() << "\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << "\n";
}
```
