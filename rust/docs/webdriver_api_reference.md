# rswebdriver API Reference

Languages: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | English | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Crate:

```rust
use rswebdriver::*;
```

This document lists the public API of the Rust `rswebdriver` crate.

## Quick Start

```rust
use rswebdriver::{By, WebDriver};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let driver = WebDriver::firefox(true)?;
    driver.get("https://example.com/")?;

    let heading = driver.find_element(By::css_selector("h1"))?;
    println!("{}", driver.title()?);
    println!("{}", heading.text()?);

    driver.quit()?;
    Ok(())
}
```

## Result Alias

```rust
pub type Result<T> = std::result::Result<T, WebDriverError>;
```

Convenience result type used by this crate.

## enum Browser

```rust
pub enum Browser {
    Firefox,
    Chrome,
    Edge,
}
```

Browser type used for the WebDriver session.

| Member | Description |
| --- | --- |
| `as_webdriver_name()` | Returns `firefox`, `chrome`, or `MicrosoftEdge`. |
| `driver_file_name()` | Returns the platform-specific driver executable name. |
| `FromStr` | Accepts `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, and `microsoftedge`. |
| `Display` | Writes the WebDriver capability name. |

## enum LocatorStrategy

```rust
pub enum LocatorStrategy {
    Id,
    Name,
    CssSelector,
    XPath,
    LinkText,
    PartialLinkText,
    TagName,
}
```

Element lookup strategy. Most code should use the `By` factory functions.

## struct By

```rust
pub struct By {
    pub strategy: LocatorStrategy,
    pub value: String,
}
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

```rust
pub struct BrowserOptions {
    pub browser: Browser,
    pub headless: bool,
    pub browser_binary: Option<PathBuf>,
    pub arguments: Vec<String>,
}
```

| Field | Default | Description |
| --- | --- | --- |
| `browser` | `Browser::Firefox` | Browser to launch. |
| `headless` | `true` | Runs the browser without a visible window when true. |
| `browser_binary` | `None` | Explicit browser executable path. |
| `arguments` | empty | Extra browser startup arguments. |

## struct ServiceOptions

```rust
pub struct ServiceOptions {
    pub auto_start: bool,
    pub driver_executable: Option<PathBuf>,
    pub port: Option<u16>,
    pub log_path: Option<PathBuf>,
    pub arguments: Vec<String>,
    pub startup_timeout: Duration,
}
```

| Field | Default | Description |
| --- | --- | --- |
| `auto_start` | `true` | Starts the WebDriver service automatically. |
| `driver_executable` | `None` | Explicit driver executable path. |
| `port` | `None` | Selects a free port when auto-starting. Required when `auto_start` is `false`. |
| `log_path` | `None` | Destination for service stdout/stderr logs. |
| `arguments` | empty | Extra arguments passed to the driver service. |
| `startup_timeout` | `15 seconds` | Maximum time to wait for service startup. |

## struct DebugOptions

```rust
pub struct DebugOptions {
    pub enabled: bool,
    pub dump_http: bool,
    pub keep_driver_alive: bool,
    pub log_path: Option<PathBuf>,
}
```

| Field | Default | Description |
| --- | --- | --- |
| `enabled` | `false` | Enables debug logging. |
| `dump_http` | `false` | Logs WebDriver HTTP requests and responses. |
| `keep_driver_alive` | `false` | Avoids forcing the driver process to stop on shutdown. |
| `log_path` | `None` | HTTP log path. Uses `webdriver-http.log` when empty. |

## struct WebDriverConfig

```rust
pub struct WebDriverConfig {
    pub browser: BrowserOptions,
    pub service: ServiceOptions,
    pub debug: DebugOptions,
    pub http_timeout: Duration,
}
```

Top-level configuration for `WebDriver`.

## struct WebDriverError

```rust
pub struct WebDriverError
```

Error type used by this crate.

| Member | Description |
| --- | --- |
| `new(message)` | Creates a general error. |
| `protocol(message, status, method, path, body)` | Creates an error with WebDriver HTTP details. |
| `http_status()` | Returns the optional HTTP status code. |
| `method()` | Returns the optional HTTP method. |
| `path()` | Returns the optional WebDriver API path. |
| `response_body()` | Returns the optional raw response body. |

## struct WebElement

```rust
pub struct WebElement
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

## struct WebDriver

```rust
pub struct WebDriver
```

Owns a browser session and provides navigation, lookup, script execution, and shutdown operations. `WebDriver` is cloneable; clones share the same session.

| Member | Description |
| --- | --- |
| `new(config)` | Starts a WebDriver service when configured and creates a browser session. |
| `firefox(headless)` | Creates a Firefox session. |
| `chrome(headless)` | Creates a Chrome session. |
| `edge(headless)` | Creates an Edge session. |
| `get(url)` | Navigates to a URL. |
| `current_url()` | Returns the current page URL. |
| `title()` | Returns the current page title. |
| `find_element(by)` | Returns the first matching element. |
| `find_elements(by)` | Returns all matching elements. |
| `execute_script_strings(script)` | Executes JavaScript and converts a `string[]` result to `Vec<String>`. |
| `set_implicit_wait(timeout)` | Sets the implicit wait duration. |
| `quit()` | Ends the browser session. |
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
