# cppwebdriver

语言: [العربية](README.ar.md) | 中文 | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`cppwebdriver` 是一个小型 C++23 WebDriver 客户端。

它直接使用 W3C WebDriver HTTP API，能够自动启动 WebDriver 进程，并支持 Firefox、Chrome 和 Edge。默认浏览器为 Firefox。

## 要求

Windows:

- Visual Studio 2026 或其他支持 C++23 的 MSVC 环境
- CMake
- Firefox 和 `geckodriver.exe`

Linux:

- GCC 13+ 或 Clang 17+
- CMake
- Firefox 和 `geckodriver`

## 构建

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

禁用示例:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## 最小示例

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

## 调试日志

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## 公开 API

请参阅 [docs/webdriver_api_reference.zh.md](docs/webdriver_api_reference.zh.md)。
