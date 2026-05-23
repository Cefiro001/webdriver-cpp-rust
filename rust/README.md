# rswebdriver

Languages: [العربية](README.ar.md) | [中文](README.zh.md) | English | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`rswebdriver` is a small Rust WebDriver client built with the standard library only.

It uses the W3C WebDriver HTTP API directly, starts the driver process automatically, and supports Firefox, Chrome, and Edge. Firefox is the default browser.

## Requirements

- Rust 2024 edition-capable toolchain
- Firefox and `geckodriver`

On Windows, use `geckodriver.exe`.

## Build

```bash
cargo build --release --examples
```

## Minimal Example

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

## Debug Logging

```rust
use rswebdriver::{WebDriver, WebDriverConfig};
use std::path::PathBuf;

let mut config = WebDriverConfig::default();
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = Some(PathBuf::from("webdriver-http.log"));
config.service.log_path = Some(PathBuf::from("webdriver-service.log"));

let driver = WebDriver::new(config)?;
```

## Public API

See [docs/webdriver_api_reference.md](docs/webdriver_api_reference.md).
