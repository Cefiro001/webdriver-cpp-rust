# Referencia de API de rswebdriver

Idiomas: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | Español | [日本語](webdriver_api_reference.ja.md)

Crate:

```rust
use rswebdriver::*;
```

## Inicio rápido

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

## enum Browser

```rust
pub enum Browser {
    Firefox,
    Chrome,
    Edge,
}
```

Tipo de navegador que se usará.

Métodos principales:

```rust
pub fn as_webdriver_name(self) -> &'static str
pub fn driver_file_name(self) -> &'static str
```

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

Representa la estrategia de búsqueda de elementos. Normalmente se crea mediante las funciones de `By`.

## struct By

```rust
pub struct By {
    pub strategy: LocatorStrategy,
    pub value: String,
}
```

Funciones de creación:

```rust
pub fn id(value: impl Into<String>) -> Self
pub fn name(value: impl Into<String>) -> Self
pub fn css_selector(value: impl Into<String>) -> Self
pub fn xpath(value: impl Into<String>) -> Self
pub fn link_text(value: impl Into<String>) -> Self
pub fn partial_link_text(value: impl Into<String>) -> Self
pub fn tag_name(value: impl Into<String>) -> Self
```

## struct BrowserOptions

```rust
pub struct BrowserOptions {
    pub browser: Browser,
    pub headless: bool,
    pub browser_binary: Option<PathBuf>,
    pub arguments: Vec<String>,
}
```

Opciones de inicio del navegador.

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

Opciones de inicio del servicio WebDriver.

## struct DebugOptions

```rust
pub struct DebugOptions {
    pub enabled: bool,
    pub dump_http: bool,
    pub keep_driver_alive: bool,
    pub log_path: Option<PathBuf>,
}
```

Configuración de registro de depuración.

## struct WebDriverConfig

```rust
pub struct WebDriverConfig {
    pub browser: BrowserOptions,
    pub service: ServiceOptions,
    pub debug: DebugOptions,
    pub http_timeout: Duration,
}
```

Configuración general de WebDriver.

## struct WebDriverError

```rust
pub struct WebDriverError
```

Tipo de error para errores de la API WebDriver o fallos de comunicación.

Métodos principales:

```rust
pub fn http_status(&self) -> Option<u16>
pub fn method(&self) -> Option<&str>
pub fn path(&self) -> Option<&str>
pub fn response_body(&self) -> Option<&str>
```

## struct WebElement

```rust
pub struct WebElement
```

Representa un elemento DOM.

Métodos principales:

```rust
pub fn id(&self) -> &str
pub fn text(&self) -> Result<String>
pub fn attribute(&self, name: &str) -> Result<String>
pub fn click(&self) -> Result<()>
pub fn clear(&self) -> Result<()>
pub fn send_keys(&self, text: &str) -> Result<()>
```

## struct WebDriver

```rust
pub struct WebDriver
```

Tipo principal que administra la sesión del navegador.

Creación:

```rust
pub fn new(config: WebDriverConfig) -> Result<Self>
pub fn firefox(headless: bool) -> Result<Self>
pub fn chrome(headless: bool) -> Result<Self>
pub fn edge(headless: bool) -> Result<Self>
```

Operaciones de página:

```rust
pub fn get(&self, url: &str) -> Result<()>
pub fn current_url(&self) -> Result<String>
pub fn title(&self) -> Result<String>
```

Búsqueda de elementos:

```rust
pub fn find_element(&self, by: By) -> Result<WebElement>
pub fn find_elements(&self, by: By) -> Result<Vec<WebElement>>
```

Ejecución de JavaScript:

```rust
pub fn execute_script_strings(&self, script: &str) -> Result<Vec<String>>
```

Ejecuta JavaScript que debe devolver un arreglo de cadenas y lo convierte en `Vec<String>`.

Ejemplo:

```rust
let values = driver.execute_script_strings(
    "return [window.location.href, document.title];"
)?;
```

Espera y cierre:

```rust
pub fn set_implicit_wait(&self, timeout: Duration) -> Result<()>
pub fn quit(&self) -> Result<()>
pub fn active(&self) -> bool
```

## Búsqueda del ejecutable WebDriver

Se busca en este orden:

1. `ServiceOptions::driver_executable`
2. Variables de entorno
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Directorio actual
4. `./drivers`
5. `PATH`
