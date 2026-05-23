# rswebdriver

语言: [العربية](README.ar.md) | 中文 | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`rswebdriver` 是一个仅使用 Rust 标准库构建的小型 WebDriver 客户端。

它直接使用 W3C WebDriver HTTP API，能够自动启动 WebDriver 进程，并支持 Firefox、Chrome 和 Edge。默认浏览器为 Firefox。

## 要求

- 支持 Rust 2024 edition 的 Rust 工具链
- Firefox 和 `geckodriver`

在 Windows 上使用 `geckodriver.exe`。

## 构建

```bash
cargo build --release --examples
```

## 最小示例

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

## 调试日志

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

## 公开 API

请参阅 [docs/webdriver_api_reference.zh.md](docs/webdriver_api_reference.zh.md)。
