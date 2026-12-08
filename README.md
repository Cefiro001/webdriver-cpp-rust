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
3. Absolute directories in `PATH`

To use a driver stored alongside the project, set `service.driver_executable` to its exact path. Auto-start verifies that the connected loopback socket belongs to the child before sending each request. Linux requires access to the child's descriptors through procfs. With auto-start disabled, the caller selects and trusts the existing service.

HTTP diagnostics record the method, status and byte counts. When specifying a debug or service log, use a private directory and a regular file owned by the running account. Existing logs with broad permissions, linked paths and Windows network or device paths are rejected. On Windows use an ordinary local drive path. Choose a new filename when migrating a legacy log with broader access.

Each response body is limited to 64 MiB. JSON responses support up to 64 levels of nesting and 65,536 values in total, counting each array and object as a value. Retrieve larger script results in batches.

On Windows the driver inherits only its standard streams. If the embedding application launches other children concurrently, give those launches an explicit handle list too. A launch that inherits all handles can pick up a temporary standard stream during driver startup.

C++ auto-start on Linux requires Linux 5.4 or later with pidfd support for identifying, signaling and reaping the child. Other processes with access to the driver's loopback port can connect to it. Where users cross trust boundaries, run each client and driver together in a dedicated VM or isolated network namespace.

Both bindings reject ordinary commands once session shutdown starts. If a transport failure leaves deletion unconfirmed, call `quit()` again on the same driver to retry.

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
