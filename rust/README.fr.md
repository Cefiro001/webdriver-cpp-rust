# rswebdriver

Langues: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | Français | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`rswebdriver` est un petit client WebDriver pour Rust construit uniquement avec la bibliothèque standard.

Il utilise directement l'API HTTP W3C WebDriver, démarre automatiquement le processus WebDriver et prend en charge Firefox, Chrome et Edge. Firefox est le navigateur par défaut.

## Prérequis

- Chaîne d'outils Rust compatible avec Rust 2024 edition
- Firefox et `geckodriver`

Sous Windows, utilisez `geckodriver.exe`.

## Compilation

```bash
cargo build --release --examples
```

## Exemple minimal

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

## Journalisation de débogage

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

## API publique

Consultez [docs/webdriver_api_reference.fr.md](docs/webdriver_api_reference.fr.md).
