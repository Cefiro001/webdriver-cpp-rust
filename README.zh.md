# C++ 和 Rust WebDriver 客户端

语言: [العربية](README.ar.md) | 中文 | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

本仓库包含面向 C++ 和 Rust 的小型、低依赖 WebDriver 客户端。

两个客户端都会直接调用 W3C WebDriver HTTP API，能够自动启动 WebDriver 进程。默认浏览器为 Firefox，同时 API 中也保留了 Chrome 和 Edge 支持。

## 目录结构

- `cpp/`: C++23 WebDriver 库
- `rust/`: Rust 2024 edition WebDriver 库

## 功能

- 自动启动 `geckodriver`、`chromedriver` 或 `msedgedriver`
- 支持 Firefox、Chrome 和 Edge
- 支持元素查找、文本/属性读取、点击、清空、发送按键、隐式等待，以及返回字符串数组的 JavaScript 执行
- 支持 Windows 和 Linux
- 对 HTTP 响应进行大小限制和边界检查
- 提供 WebDriver 服务日志和 HTTP 通信调试日志

## 驱动查找顺序

驱动可执行文件按以下顺序查找:

1. 配置中显式指定的驱动路径
2. 环境变量
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. 当前工作目录
4. `./drivers`
5. `PATH`

在 Windows 上使用带 `.exe` 的文件名。在 Linux 上不使用扩展名。

## 构建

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

更多细节请参阅各子目录的 README。

- [C++ README](cpp/README.zh.md)
- [Rust README](rust/README.zh.md)
