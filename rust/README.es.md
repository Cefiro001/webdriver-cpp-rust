# rswebdriver

Idiomas: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | Español | [日本語](README.ja.md)

`rswebdriver` es un cliente WebDriver pequeño para Rust construido solo con la biblioteca estándar.

Llama directamente a la API HTTP W3C WebDriver, puede iniciar el proceso del driver automáticamente y es compatible con Firefox, Chrome y Edge. Firefox es el navegador predeterminado.

## Requisitos

- Toolchain de Rust compatible con Rust 2024 edition
- Firefox y `geckodriver`

En Windows se usa `geckodriver.exe`.

## Compilación

```bash
cargo build --release --examples
```

## Ejemplo mínimo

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

## Registro de depuración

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

## API pública

- [Referencia de API en español](docs/webdriver_api_reference.es.md)
- [English API Reference](docs/webdriver_api_reference.md)
- [日本語APIリファレンス](docs/webdriver_api_reference.ja.md)
