# Справочник API cppwebdriver

Языки: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | Русский | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Заголовок:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

Пространство имен:

```cpp
namespace cppwebdriver
```

Этот документ перечисляет публичный API, доступный после подключения `webdriver.hpp`.

## Быстрый старт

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

Тип браузера для сессии WebDriver.

| Значение | Описание |
| --- | --- |
| `Firefox` | Использует Firefox с geckodriver. |
| `Chrome` | Использует Google Chrome с chromedriver. |
| `Edge` | Использует Microsoft Edge с msedgedriver. |

## enum LocatorStrategy

Стратегия поиска элементов: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`. Обычно следует использовать фабричные функции `By`.

## Функции преобразования браузера

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

- `to_string` возвращает имя для capabilities WebDriver.
- `browser_from_string` принимает `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`.
- Неподдерживаемое имя вызывает `std::invalid_argument`.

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

Условие поиска для `find_element` и `find_elements`.

| Функция | Описание |
| --- | --- |
| `By::id(value)` | Поиск по HTML-атрибуту `id`. |
| `By::name(value)` | Поиск по HTML-атрибуту `name`. |
| `By::css_selector(value)` | Поиск по CSS-селектору. |
| `By::xpath(value)` | Поиск по XPath. |
| `By::link_text(value)` | Поиск ссылки по точному тексту. |
| `By::partial_link_text(value)` | Поиск ссылки по части текста. |
| `By::tag_name(value)` | Поиск по имени HTML-тега. |

## struct BrowserOptions

| Поле | По умолчанию | Описание |
| --- | --- | --- |
| `browser` | `Browser::Firefox` | Запускаемый браузер. |
| `headless` | `true` | Запуск без видимого окна. |
| `browser_binary` | пусто | Явный путь к исполняемому файлу браузера. |
| `arguments` | пусто | Дополнительные аргументы запуска браузера. |

## struct ServiceOptions

| Поле | По умолчанию | Описание |
| --- | --- | --- |
| `auto_start` | `true` | Автоматически запускает службу WebDriver. |
| `driver_executable` | пусто | Явный путь к исполняемому файлу драйвера. |
| `port` | `0` | При `0` автоматически выбирается свободный порт. |
| `log_path` | пусто | Путь для журналов stdout/stderr службы. |
| `arguments` | пусто | Дополнительные аргументы службы драйвера. |
| `startup_timeout` | `15 секунд` | Максимальное ожидание запуска службы. |

Если `auto_start` равно `false`, укажите в `port` порт уже запущенной службы WebDriver.

## struct DebugOptions

| Поле | По умолчанию | Описание |
| --- | --- | --- |
| `enabled` | `false` | Включает отладочные журналы. |
| `dump_http` | `false` | Записывает только метод HTTP, код состояния и размеры тел сообщений. |
| `keep_driver_alive` | `false` | Не завершает принудительно процесс драйвера при закрытии. |
| `log_path` | пусто | Путь HTTP-журнала. Если пусто, используется `webdriver-http.log`. |

## struct WebDriverConfig

Основная конфигурация, содержащая `browser`, `service`, `debug` и `http_timeout`.

## class WebDriverError

Исключение, возникающее при ошибке WebDriver HTTP API или сбое связанного запроса.

| Член | Описание |
| --- | --- |
| `http_status()` | HTTP-код состояния. |
| `method()` | HTTP-метод, который завершился ошибкой. |
| `path()` | Путь WebDriver API, который завершился ошибкой. |
| `response_body()` | Исходное тело ответа службы WebDriver. |

## class WebElement

Представляет DOM-элемент, возвращенный `find_element` или `find_elements`.

| Член | Описание |
| --- | --- |
| `id()` | Возвращает внутренний идентификатор элемента WebDriver. |
| `text()` | Возвращает видимый текст в UTF-8. |
| `attribute(name)` | Возвращает значение атрибута. |
| `click()` | Щелкает по элементу. |
| `clear()` | Очищает элемент ввода. |
| `send_keys(text)` | Отправляет UTF-8 текст в элемент ввода. |

Операции над пустым `WebElement`, созданным по умолчанию, вызывают `std::logic_error`.

## class WebDriver

Управляет сессией браузера. `WebDriver` можно перемещать, но нельзя копировать.

| Член | Описание |
| --- | --- |
| `WebDriver(config)` | Запускает настроенную службу и создает сессию. |
| `firefox(headless)` | Создает сессию Firefox. |
| `chrome(headless)` | Создает сессию Chrome. |
| `edge(headless)` | Создает сессию Edge. |
| `get(url)` | Переходит по URL. |
| `current_url()` | Возвращает текущий URL страницы. |
| `title()` | Возвращает заголовок страницы. |
| `find_element(by)` | Возвращает первый подходящий элемент. |
| `find_elements(by)` | Возвращает все подходящие элементы. |
| `execute_script_strings(script)` | Выполняет JavaScript и преобразует результат `string[]` в `std::vector<std::string>`. |
| `set_implicit_wait(timeout)` | Устанавливает неявное ожидание. |
| `quit()` | Завершает сессию. Можно вызывать несколько раз. |
| `active()` | Показывает, активна ли сессия. |

## Поиск драйвера

Порядок поиска: `ServiceOptions::driver_executable`, переменные окружения, затем каталоги из `PATH`, заданные абсолютными путями.

Переменные: Firefox использует `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`, Chrome использует `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`, Edge использует `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`.
