# cppwebdriver

Idiomas: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | Español | [日本語](README.ja.md)

`cppwebdriver` es un cliente WebDriver pequeño para C++23.

Llama directamente a la API HTTP W3C WebDriver, puede iniciar el proceso del driver automáticamente y es compatible con Firefox, Chrome y Edge. Firefox es el navegador predeterminado.

## Requisitos

Windows:

- Visual Studio 2026 u otro entorno MSVC compatible con C++23
- CMake
- Firefox y `geckodriver.exe`

Linux:

- GCC 13+ o Clang 17+
- CMake
- Firefox y `geckodriver`

## Compilación

Windows:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Visual Studio 2026 (`.slnx`):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" .\cppwebdriver.slnx /m /p:Configuration=Release /p:Platform=x64
```

También puede abrir `cppwebdriver.slnx` directamente en Visual Studio 2026 y compilar `Debug|x64` o `Release|x64`. Los archivos generados se escriben en `bin\x64\<Configuration>\`.

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Para desactivar los ejemplos:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## Ejemplo mínimo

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

## Registro de depuración

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## API pública

- [Referencia de API en español](docs/webdriver_api_reference.es.md)
- [English API Reference](docs/webdriver_api_reference.md)
- [日本語APIリファレンス](docs/webdriver_api_reference.ja.md)
