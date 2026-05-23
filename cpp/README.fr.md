# cppwebdriver

Langues: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | Français | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

`cppwebdriver` est un petit client WebDriver pour C++23.

Il utilise directement l'API HTTP W3C WebDriver, démarre automatiquement le processus WebDriver et prend en charge Firefox, Chrome et Edge. Firefox est le navigateur par défaut.

## Prérequis

Windows:

- Visual Studio 2026 ou un autre environnement MSVC compatible C++23
- CMake
- Firefox et `geckodriver.exe`

Linux:

- GCC 13+ ou Clang 17+
- CMake
- Firefox et `geckodriver`

## Compilation

Windows:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Visual Studio 2026 (`.slnx`):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" .\cppwebdriver.slnx /m /p:Configuration=Release /p:Platform=x64
```

Vous pouvez aussi ouvrir `cppwebdriver.slnx` directement dans Visual Studio 2026 et compiler `Debug|x64` ou `Release|x64`. Les sorties sont placées dans `bin\x64\<Configuration>\`.

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Désactiver les exemples:

```bash
cmake -S . -B build -DCPPWEBDRIVER_BUILD_EXAMPLES=OFF
```

## Exemple minimal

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

## Journalisation de débogage

```cpp
cppwebdriver::WebDriverConfig config;
config.debug.enabled = true;
config.debug.dump_http = true;
config.debug.log_path = "webdriver-http.log";
config.service.log_path = "webdriver-service.log";

cppwebdriver::WebDriver driver(config);
```

## API publique

Consultez [docs/webdriver_api_reference.fr.md](docs/webdriver_api_reference.fr.md).
