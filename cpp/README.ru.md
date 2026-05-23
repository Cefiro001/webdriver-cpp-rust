# cppwebdriver

Языки: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | Русский | [Español](README.es.md) | [日本語](README.ja.md)

`cppwebdriver` — небольшой клиент WebDriver для C++23.

Он напрямую использует W3C WebDriver HTTP API, автоматически запускает процесс WebDriver и поддерживает Firefox, Chrome и Edge. Firefox используется по умолчанию.

## Требования

Windows:

- Visual Studio 2026 или другая среда MSVC с поддержкой C++23
- CMake
- Firefox и `geckodriver.exe`

Linux:

- GCC 13+ или Clang 17+
- CMake
- Firefox и `geckodriver`

## Сборка

Windows:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Отключить примеры:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## Минимальный пример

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

## Отладочное логирование

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## Публичный API

См. [docs/webdriver_api_reference.ru.md](docs/webdriver_api_reference.ru.md).
