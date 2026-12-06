# Справочник API rswebdriver

Языки: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | Русский | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Crate:

```rust
use rswebdriver::*;
```

Этот документ перечисляет публичный API Rust-crate `rswebdriver`.

## Быстрый старт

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

## Псевдоним Result

`pub type Result<T> = std::result::Result<T, WebDriverError>;`

## enum Browser

Тип браузера: `Firefox`, `Chrome`, `Edge`.

| Член | Описание |
| --- | --- |
| `as_webdriver_name()` | Возвращает `firefox`, `chrome` или `MicrosoftEdge`. |
| `driver_file_name()` | Возвращает имя исполняемого файла драйвера для платформы. |
| `FromStr` | Принимает `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`. |
| `Display` | Выводит имя capability WebDriver. |

## enum LocatorStrategy

Стратегия поиска элементов: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`. Обычно следует использовать фабричные функции `By`.

## struct By

`By` содержит публичные поля `strategy: LocatorStrategy` и `value: String`. Передается в `find_element` и `find_elements`.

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
| `browser_binary` | `None` | Явный путь к исполняемому файлу браузера. |
| `arguments` | пусто | Дополнительные аргументы запуска браузера. |

## struct ServiceOptions

| Поле | По умолчанию | Описание |
| --- | --- | --- |
| `auto_start` | `true` | Автоматически запускает службу WebDriver. |
| `driver_executable` | `None` | Явный путь к исполняемому файлу драйвера. |
| `port` | `None` | При автозапуске выбирает свободный порт. Обязателен, если `auto_start` равно `false`. |
| `log_path` | `None` | Путь для журналов stdout/stderr службы. |
| `arguments` | пусто | Дополнительные аргументы службы драйвера. |
| `startup_timeout` | `15 секунд` | Максимальное ожидание запуска службы. |

## struct DebugOptions

| Поле | По умолчанию | Описание |
| --- | --- | --- |
| `enabled` | `false` | Включает отладочные журналы. |
| `dump_http` | `false` | Записывает только метод HTTP, код состояния и размеры тел сообщений. |
| `keep_driver_alive` | `false` | Не завершает принудительно процесс драйвера при закрытии. |
| `log_path` | `None` | Путь HTTP-журнала. Если пусто, используется `webdriver-http.log`. |

## struct WebDriverConfig

Основная конфигурация, содержащая `browser`, `service`, `debug` и `http_timeout`.

## struct WebDriverError

Тип ошибки crate.

| Член | Описание |
| --- | --- |
| `new(message)` | Создает общую ошибку. |
| `protocol(message, status, method, path, body)` | Создает ошибку с HTTP-данными WebDriver. |
| `http_status()` | Возвращает необязательный HTTP-код состояния. |
| `method()` | Возвращает необязательный HTTP-метод. |
| `path()` | Возвращает необязательный путь WebDriver API. |
| `response_body()` | Возвращает необязательное исходное тело ответа. |

## struct WebElement

Представляет DOM-элемент, возвращенный `find_element` или `find_elements`.

| Член | Описание |
| --- | --- |
| `id()` | Возвращает внутренний идентификатор элемента WebDriver. |
| `text()` | Возвращает видимый текст в UTF-8. |
| `attribute(name)` | Возвращает значение атрибута. |
| `click()` | Щелкает по элементу. |
| `clear()` | Очищает элемент ввода. |
| `send_keys(text)` | Отправляет UTF-8 текст в элемент ввода. |

## struct WebDriver

Управляет сессией браузера. `WebDriver` можно клонировать; клоны разделяют одну сессию.

| Член | Описание |
| --- | --- |
| `new(config)` | Запускает настроенную службу и создает сессию. |
| `firefox(headless)` | Создает сессию Firefox. |
| `chrome(headless)` | Создает сессию Chrome. |
| `edge(headless)` | Создает сессию Edge. |
| `get(url)` | Переходит по URL. |
| `current_url()` | Возвращает текущий URL страницы. |
| `title()` | Возвращает заголовок страницы. |
| `find_element(by)` | Возвращает первый подходящий элемент. |
| `find_elements(by)` | Возвращает все подходящие элементы. |
| `execute_script_strings(script)` | Выполняет JavaScript и преобразует результат `string[]` в `Vec<String>`. |
| `set_implicit_wait(timeout)` | Устанавливает неявное ожидание. |
| `quit()` | Завершает сессию. |
| `active()` | Показывает, активна ли сессия. |

## Поиск драйвера

Порядок поиска: `ServiceOptions::driver_executable`, переменные окружения, затем каталоги из `PATH`, заданные абсолютными путями.

Переменные: Firefox использует `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`, Chrome использует `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`, Edge использует `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`.
