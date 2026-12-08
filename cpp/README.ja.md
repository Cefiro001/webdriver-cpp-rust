# cppwebdriver

言語: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | 日本語

`cppwebdriver` は C++23 向けの小さな WebDriver クライアントです。

W3C WebDriver HTTP API を直接呼び出し、WebDriverプロセスを自動起動できます。Firefox、Chrome、Edgeに対応し、既定ではFirefoxを使用します。

## 必要なもの

Windows:

- Visual Studio 2026、または C++23 対応MSVC環境
- CMake
- Firefox と `geckodriver.exe`

Linux:

- GCC 13+ または Clang 17+
- CMake
- Firefox と `geckodriver`

## ビルド

Windows:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Visual Studio 2026 (`.slnx`):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" .\cppwebdriver.slnx /m /p:Configuration=Release /p:Platform=x64
```

`cppwebdriver.slnx` を Visual Studio 2026 で直接開き、`Debug|x64` または `Release|x64` を選んでビルドできます。出力先は `bin\x64\<Configuration>\` です。

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

サンプルをビルドしない場合:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## 最小サンプル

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

## デバッグログ

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## 公開API

- [日本語APIリファレンス](docs/webdriver_api_reference.ja.md)
- [English API Reference](docs/webdriver_api_reference.md)
- [Referencia de API en español](docs/webdriver_api_reference.es.md)
