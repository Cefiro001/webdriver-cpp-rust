# rswebdriver API 参考

语言: [العربية](webdriver_api_reference.ar.md) | 中文 | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Crate:

```rust
use rswebdriver::*;
```

本文档列出 Rust 版 `rswebdriver` crate 的公开 API。

## 快速开始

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

## Result 类型别名

`pub type Result<T> = std::result::Result<T, WebDriverError>;`

## enum Browser

浏览器类型: `Firefox`, `Chrome`, `Edge`。

| 成员 | 说明 |
| --- | --- |
| `as_webdriver_name()` | 返回 `firefox`、`chrome` 或 `MicrosoftEdge`。 |
| `driver_file_name()` | 返回当前平台的驱动可执行文件名。 |
| `FromStr` | 支持 `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`。 |
| `Display` | 输出 WebDriver capability 名称。 |

## enum LocatorStrategy

元素查找策略: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`。通常应使用 `By` 的工厂函数。

## struct By

`By` 包含公开字段 `strategy: LocatorStrategy` 和 `value: String`，用于 `find_element` / `find_elements`。

| 函数 | 说明 |
| --- | --- |
| `By::id(value)` | 按 HTML `id` 属性查找。 |
| `By::name(value)` | 按 HTML `name` 属性查找。 |
| `By::css_selector(value)` | 按 CSS 选择器查找。 |
| `By::xpath(value)` | 按 XPath 查找。 |
| `By::link_text(value)` | 按链接完整文本查找。 |
| `By::partial_link_text(value)` | 按链接部分文本查找。 |
| `By::tag_name(value)` | 按 HTML 标签名查找。 |

## struct BrowserOptions

| 字段 | 默认值 | 说明 |
| --- | --- | --- |
| `browser` | `Browser::Firefox` | 要启动的浏览器。 |
| `headless` | `true` | 为 `true` 时无窗口运行。 |
| `browser_binary` | `None` | 显式指定浏览器可执行文件路径。 |
| `arguments` | 空 | 传给浏览器的额外启动参数。 |

## struct ServiceOptions

| 字段 | 默认值 | 说明 |
| --- | --- | --- |
| `auto_start` | `true` | 自动启动 WebDriver 服务。 |
| `driver_executable` | `None` | 显式指定驱动可执行文件路径。 |
| `port` | `None` | 自动启动时选择空闲端口。`auto_start` 为 `false` 时必须指定。 |
| `log_path` | `None` | 服务 stdout/stderr 日志路径。 |
| `arguments` | 空 | 传给驱动服务的额外参数。 |
| `startup_timeout` | `15秒` | 等待服务启动的最长时间。 |

## struct DebugOptions

| 字段 | 默认值 | 说明 |
| --- | --- | --- |
| `enabled` | `false` | 启用调试日志。 |
| `dump_http` | `false` | 记录 WebDriver HTTP 请求和响应。 |
| `keep_driver_alive` | `false` | 关闭时不强制结束驱动进程。 |
| `log_path` | `None` | HTTP 日志路径，空时使用 `webdriver-http.log`。 |

## struct WebDriverConfig

包含 `browser`, `service`, `debug`, `http_timeout` 的顶层配置。

## struct WebDriverError

本 crate 的错误类型。

| 成员 | 说明 |
| --- | --- |
| `new(message)` | 创建一般错误。 |
| `protocol(message, status, method, path, body)` | 创建带 WebDriver HTTP 详情的错误。 |
| `http_status()` | 返回可选 HTTP 状态码。 |
| `method()` | 返回可选 HTTP 方法。 |
| `path()` | 返回可选 WebDriver API 路径。 |
| `response_body()` | 返回可选原始响应正文。 |

## struct WebElement

表示由 `find_element` 或 `find_elements` 返回的一个 DOM 元素。

| 成员 | 说明 |
| --- | --- |
| `id()` | 返回内部 WebDriver 元素 ID。 |
| `text()` | 返回 UTF-8 可见文本。 |
| `attribute(name)` | 返回属性值。 |
| `click()` | 点击元素。 |
| `clear()` | 清空输入元素。 |
| `send_keys(text)` | 向输入元素发送 UTF-8 文本。 |

## struct WebDriver

管理浏览器会话。`WebDriver` 可克隆，克隆值共享同一个会话。

| 成员 | 说明 |
| --- | --- |
| `new(config)` | 根据配置启动服务并创建浏览器会话。 |
| `firefox(headless)` | 创建 Firefox 会话。 |
| `chrome(headless)` | 创建 Chrome 会话。 |
| `edge(headless)` | 创建 Edge 会话。 |
| `get(url)` | 打开指定 URL。 |
| `current_url()` | 返回当前页面 URL。 |
| `title()` | 返回当前页面标题。 |
| `find_element(by)` | 返回第一个匹配元素。 |
| `find_elements(by)` | 返回全部匹配元素。 |
| `execute_script_strings(script)` | 执行 JavaScript，并把 `string[]` 结果转换为 `Vec<String>`。 |
| `set_implicit_wait(timeout)` | 设置隐式等待时间。 |
| `quit()` | 结束浏览器会话。 |
| `active()` | 返回会话是否仍然有效。 |

## 驱动查找

查找顺序: `ServiceOptions::driver_executable`、环境变量、当前工作目录、`./drivers`、`PATH`。

环境变量: Firefox 使用 `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`，Chrome 使用 `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`，Edge 使用 `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`。
