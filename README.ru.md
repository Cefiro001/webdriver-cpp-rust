# Клиенты WebDriver для C++ и Rust

Языки: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | Русский | [Español](README.es.md) | [日本語](README.ja.md)

Этот репозиторий содержит небольшие клиенты WebDriver для C++ и Rust с минимальным числом зависимостей.

Оба клиента напрямую используют W3C WebDriver HTTP API, могут автоматически запускать процесс драйвера и по умолчанию ориентированы на Firefox. Поддержка Chrome и Edge также доступна через API.

## Структура

- `cpp/`: библиотека WebDriver для C++23
- `rust/`: библиотека WebDriver для Rust 2024 edition

## Возможности

- Автоматический запуск `geckodriver`, `chromedriver` или `msedgedriver`
- Поддержка Firefox, Chrome и Edge
- Поиск элементов, получение текста и атрибутов, щелчки, очистка, ввод клавиш, неявные ожидания и выполнение JavaScript с возвратом массивов строк
- Работа в Windows и Linux
- Проверки размера и ограниченная обработка HTTP-ответов
- Отладочное логирование службы WebDriver и HTTP-трафика

## Поиск драйвера

Исполняемый файл драйвера ищется в следующем порядке:

1. Явный путь в конфигурации
2. Переменные окружения
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Текущий рабочий каталог
4. `./drivers`
5. `PATH`

В Windows используются имена с `.exe`. В Linux расширение не используется.

## Сборка

C++:

```powershell
cd cpp
cmake -S . -B build -A x64
cmake --build build --config Release
```

Rust:

```powershell
cd rust
cargo build --release --examples
```

Подробности см. в README соответствующего подкаталога.

- [README для C++](cpp/README.ru.md)
- [README для Rust](rust/README.ru.md)
