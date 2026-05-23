# cppwebdriver API 参考

语言: [العربية](webdriver_api_reference.ar.md) | 中文 | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

头文件:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

命名空间:

```cpp
namespace cppwebdriver
```

本文档列出包含 `webdriver.hpp` 后可使用的公开 API。

## 快速开始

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

表示 WebDriver 会话使用的浏览器。

| 值 | 说明 |
| --- | --- |
| `Firefox` | 使用 Firefox / geckodriver。 |
| `Chrome` | 使用 Google Chrome / chromedriver。 |
| `Edge` | 使用 Microsoft Edge / msedgedriver。 |

## enum LocatorStrategy

元素查找策略: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`。通常应使用 `By` 的工厂函数。

## 浏览器转换函数

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

- `to_string` 返回 capabilities 使用的名称。
- `browser_from_string` 支持 `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`。
- 不支持的名称会抛出 `std::invalid_argument`。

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

传给 `find_element` 和 `find_elements` 的查找条件。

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
| `browser_binary` | 空 | 显式指定浏览器可执行文件路径。 |
| `arguments` | 空 | 传给浏览器的额外启动参数。 |

## struct ServiceOptions

| 字段 | 默认值 | 说明 |
| --- | --- | --- |
| `auto_start` | `true` | 自动启动 WebDriver 服务。 |
| `driver_executable` | 空 | 显式指定驱动可执行文件路径。 |
| `port` | `0` | 为 `0` 时自动选择空闲端口。 |
| `log_path` | 空 | 服务 stdout/stderr 日志路径。 |
| `arguments` | 空 | 传给驱动服务的额外参数。 |
| `startup_timeout` | `15秒` | 等待服务启动的最长时间。 |

如果 `auto_start` 为 `false`，请将 `port` 设置为已运行的 WebDriver 服务端口。

## struct DebugOptions

| 字段 | 默认值 | 说明 |
| --- | --- | --- |
| `enabled` | `false` | 启用调试日志。 |
| `dump_http` | `false` | 记录 WebDriver HTTP 请求和响应。 |
| `keep_driver_alive` | `false` | 关闭时不强制结束驱动进程。 |
| `log_path` | 空 | HTTP 日志路径，空时使用 `webdriver-http.log`。 |

## struct WebDriverConfig

包含 `browser`, `service`, `debug`, `http_timeout` 的顶层配置。

## class WebDriverError

当 WebDriver HTTP API 返回错误或请求失败时抛出的异常。

| 成员 | 说明 |
| --- | --- |
| `http_status()` | HTTP 状态码。 |
| `method()` | 失败的 HTTP 方法。 |
| `path()` | 失败的 WebDriver API 路径。 |
| `response_body()` | WebDriver 服务返回的原始响应正文。 |

## class WebElement

表示由 `find_element` 或 `find_elements` 返回的一个 DOM 元素。

| 成员 | 说明 |
| --- | --- |
| `id()` | 返回内部 WebDriver 元素 ID。 |
| `text()` | 返回 UTF-8 可见文本。 |
| `attribute(name)` | 返回属性值。 |
| `click()` | 点击元素。 |
| `clear()` | 清空输入元素。 |
| `send_keys(text)` | 向输入元素发送 UTF-8 文本。 |

对默认构造的空 `WebElement` 调用操作会抛出 `std::logic_error`。

## class WebDriver

管理浏览器会话。可移动，不可复制。

| 成员 | 说明 |
| --- | --- |
| `WebDriver(config)` | 根据配置启动服务并创建浏览器会话。 |
| `firefox(headless)` | 创建 Firefox 会话。 |
| `chrome(headless)` | 创建 Chrome 会话。 |
| `edge(headless)` | 创建 Edge 会话。 |
| `get(url)` | 打开指定 URL。 |
| `current_url()` | 返回当前页面 URL。 |
| `title()` | 返回当前页面标题。 |
| `find_element(by)` | 返回第一个匹配元素。 |
| `find_elements(by)` | 返回全部匹配元素。 |
| `execute_script_strings(script)` | 执行 JavaScript，并把 `string[]` 结果转换为 `std::vector<std::string>`。 |
| `set_implicit_wait(timeout)` | 设置隐式等待时间。 |
| `quit()` | 结束浏览器会话。可重复调用。 |
| `active()` | 返回会话是否仍然有效。 |

## 驱动查找

查找顺序: `ServiceOptions::driver_executable`、环境变量、当前工作目录、`./drivers`、`PATH`。

环境变量: Firefox 使用 `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`，Chrome 使用 `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`，Edge 使用 `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`。
