# rswebdriver

言語: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | 日本語

`rswebdriver` は Rust 標準ライブラリだけで作られた小さな WebDriver クライアントです。

W3C WebDriver HTTP API を直接呼び出し、WebDriverプロセスを自動起動できます。Firefox、Chrome、Edgeに対応し、既定ではFirefoxを使用します。

## 必要なもの

- Rust 2024 edition 対応ツールチェーン
- Firefox と `geckodriver`

Windowsでは `geckodriver.exe` を使用します。

## ビルド

```bash
cargo build --release --examples
```

## 最小サンプル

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

## デバッグログ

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

## 公開API

- [日本語APIリファレンス](docs/webdriver_api_reference.ja.md)
- [English API Reference](docs/webdriver_api_reference.md)
- [Referencia de API en español](docs/webdriver_api_reference.es.md)
