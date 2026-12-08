# cppwebdriver

Languages: [العربية](README.ar.md) | [中文](README.zh.md) | English | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`cppwebdriver` is a small C++23 WebDriver client.

It uses the W3C WebDriver HTTP API directly, starts the driver process automatically, and supports Firefox, Chrome, and Edge. Firefox is the default browser.

## Requirements

Windows:

- Visual Studio 2026 or another C++23-capable MSVC environment
- CMake
- Firefox and `geckodriver.exe`

Linux:

- GCC 13+ or Clang 17+
- CMake
- Firefox and `geckodriver`

## Build

Windows:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Visual Studio 2026 (`.slnx`):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" .\cppwebdriver.slnx /m /p:Configuration=Release /p:Platform=x64
```

You can also open `cppwebdriver.slnx` directly in Visual Studio 2026 and build `Debug|x64` or `Release|x64`. Outputs are written under `bin\x64\<Configuration>\`.

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Disable examples:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## Minimal Example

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

## Debug Logging

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## Public API

See [docs/webdriver_api_reference.md](docs/webdriver_api_reference.md).
