# cppwebdriver

اللغات: العربية | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`cppwebdriver` عميل WebDriver صغير للغة C++23.

يستخدم W3C WebDriver HTTP API مباشرة، ويبدأ عملية WebDriver تلقائيا، ويدعم Firefox وChrome وEdge. Firefox هو المتصفح الافتراضي.

## المتطلبات

Windows:

- Visual Studio 2026 أو بيئة MSVC أخرى تدعم C++23
- CMake
- Firefox و`geckodriver.exe`

Linux:

- GCC 13+ أو Clang 17+
- CMake
- Firefox و`geckodriver`

## البناء

Windows:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Visual Studio 2026 (`.slnx`):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" .\cppwebdriver.slnx /m /p:Configuration=Release /p:Platform=x64
```

يمكنك أيضا فتح `cppwebdriver.slnx` مباشرة في Visual Studio 2026 وبناء `Debug|x64` أو `Release|x64`. تكتب المخرجات في `bin\x64\<Configuration>\`.

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

تعطيل الأمثلة:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## مثال بسيط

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

## سجلات التصحيح

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## الواجهة البرمجية العامة

راجع [docs/webdriver_api_reference.ar.md](docs/webdriver_api_reference.ar.md).
