# WebDriver Clients for C++ and Rust

Languages: [العربية](README.ar.md) | [中文](README.zh.md) | English | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

This repository contains small, dependency-light WebDriver clients for C++ and Rust.

Both clients talk directly to the W3C WebDriver HTTP API, can auto-start the driver process, and are designed for Firefox by default while keeping Chrome and Edge support in the API.

## Layout

- `cpp/`: C++23 WebDriver library
- `rust/`: Rust 2024 WebDriver library

## Features

- Auto-starts `geckodriver`, `chromedriver`, or `msedgedriver`
- Supports Firefox, Chrome, and Edge
- Provides element lookup, text/attribute access, click, clear, send keys, waits, and JavaScript execution returning string arrays
- Works on Windows and Linux
- Uses size checks and bounded HTTP response handling
- Debug logging for WebDriver service and HTTP traffic

## Driver Lookup

Driver executables are searched in this order:

1. Explicit driver path in the configuration
2. Environment variables
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Current working directory
4. `./drivers`
5. `PATH`

On Windows, executable names use `.exe`. On Linux, they do not.

## Build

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

See each subdirectory README for details.
