# rswebdriver

Языки: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | Русский | [Español](README.es.md) | [日本語](README.ja.md)

`rswebdriver` — небольшой клиент WebDriver для Rust, построенный только на стандартной библиотеке.

Он напрямую использует W3C WebDriver HTTP API, автоматически запускает процесс WebDriver и поддерживает Firefox, Chrome и Edge. Firefox используется по умолчанию.

## Требования

- Инструментарий Rust с поддержкой Rust 2024 edition
- Firefox и `geckodriver`

В Windows используется `geckodriver.exe`.

## Сборка

```bash
cargo build --release --examples
```

## Минимальный пример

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

## Отладочное логирование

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

## Публичный API

См. [docs/webdriver_api_reference.ru.md](docs/webdriver_api_reference.ru.md).
