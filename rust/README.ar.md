# rswebdriver

اللغات: العربية | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`rswebdriver` عميل WebDriver صغير للغة Rust مبني باستخدام المكتبة القياسية فقط.

يستخدم W3C WebDriver HTTP API مباشرة، ويبدأ عملية WebDriver تلقائيا، ويدعم Firefox وChrome وEdge. Firefox هو المتصفح الافتراضي.

## المتطلبات

- سلسلة أدوات Rust تدعم Rust 2024 edition
- Firefox و`geckodriver`

في Windows يستخدم `geckodriver.exe`.

## البناء

```bash
cargo build --release --examples
```

## مثال بسيط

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

## سجلات التصحيح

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

## الواجهة البرمجية العامة

راجع [docs/webdriver_api_reference.ar.md](docs/webdriver_api_reference.ar.md).
