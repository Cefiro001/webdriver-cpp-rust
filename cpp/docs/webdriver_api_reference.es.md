# Referencia de API de cppwebdriver

Idiomas: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | Español | [日本語](webdriver_api_reference.ja.md)

Cabecera:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

Espacio de nombres:

```cpp
namespace cppwebdriver
```

## Inicio rápido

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

Tipo de navegador que se usará.

- `Firefox`: Firefox / geckodriver
- `Chrome`: Chrome / chromedriver
- `Edge`: Edge / msedgedriver

Funciones auxiliares:

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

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

Representa la estrategia de búsqueda de elementos. Normalmente se crea mediante las funciones estáticas de `By`.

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

Condición de búsqueda para `find_element` y `find_elements`.

Ejemplo:

```cpp
auto by_id = cppwebdriver::By::id("main");
auto by_css = cppwebdriver::By::css_selector("h1");
auto by_xpath = cppwebdriver::By::xpath("//h1");
```

## struct BrowserOptions

```cpp
struct BrowserOptions {
    Browser browser = Browser::Firefox;
    bool headless = true;
    std::filesystem::path browser_binary;
    std::vector<std::string> arguments;
};
```

- `browser`: navegador que se usará
- `headless`: si es `true`, no se muestra la ventana del navegador
- `browser_binary`: ruta del ejecutable del navegador
- `arguments`: argumentos adicionales para el navegador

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

- `auto_start`: inicia automáticamente el servicio WebDriver
- `driver_executable`: ruta del ejecutable WebDriver
- `port`: puerto del servicio. Si es `0`, se elige un puerto libre
- `log_path`: salida stdout / stderr del servicio WebDriver
- `arguments`: argumentos adicionales para el servicio
- `startup_timeout`: tiempo máximo de espera al iniciar el servicio

## struct DebugOptions

```cpp
struct DebugOptions {
    bool enabled = false;
    bool dump_http = false;
    bool keep_driver_alive = false;
    std::filesystem::path log_path;
};
```

- `enabled`: activa el registro de depuración
- `dump_http`: Registra solo el método HTTP, el estado y el tamaño de los cuerpos.
- `keep_driver_alive`: conserva el proceso WebDriver al finalizar
- `log_path`: ruta del registro HTTP

## struct WebDriverConfig

```cpp
struct WebDriverConfig {
    BrowserOptions browser;
    ServiceOptions service;
    DebugOptions debug;
    std::chrono::milliseconds http_timeout = std::chrono::seconds(30);
};
```

Configuración general de WebDriver.

## class WebDriverError

```cpp
class WebDriverError : public std::runtime_error
```

Excepción lanzada cuando la API WebDriver devuelve un error o cuando falla una operación relacionada.

Métodos principales:

```cpp
int http_status() const noexcept;
const std::string& method() const noexcept;
const std::string& path() const noexcept;
const std::string& response_body() const noexcept;
```

## class WebElement

```cpp
class WebElement
```

Representa un elemento DOM. Normalmente se obtiene mediante `WebDriver::find_element` o `WebDriver::find_elements`.

Métodos principales:

```cpp
const std::string& id() const noexcept;
std::string text();
std::string attribute(std::string_view name);
void click();
void clear();
void send_keys(std::string_view text);
```

## class WebDriver

```cpp
class WebDriver
```

Clase principal que administra la sesión del navegador.

Creación:

```cpp
explicit WebDriver(WebDriverConfig config = {});
static WebDriver firefox(bool headless = true);
static WebDriver chrome(bool headless = true);
static WebDriver edge(bool headless = true);
```

Operaciones de página:

```cpp
void get(std::string_view url);
std::string current_url();
std::string title();
```

Búsqueda de elementos:

```cpp
WebElement find_element(const By& by);
std::vector<WebElement> find_elements(const By& by);
```

Ejecución de JavaScript:

```cpp
std::vector<std::string> execute_script_strings(std::string_view script);
```

Ejecuta JavaScript que debe devolver un arreglo de cadenas y lo convierte en `std::vector<std::string>`.

Ejemplo:

```cpp
auto values = driver.execute_script_strings(R"JS(
return [window.location.href, document.title];
)JS");
```

Espera y cierre:

```cpp
void set_implicit_wait(std::chrono::milliseconds timeout);
void quit();
bool active() const noexcept;
```

## Búsqueda del ejecutable WebDriver

Se busca en este orden:

1. `ServiceOptions::driver_executable`
2. Variables de entorno
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Directorios con rutas absolutas en `PATH`
