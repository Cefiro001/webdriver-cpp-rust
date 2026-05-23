# cppwebdriver API リファレンス

言語: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | 日本語

対象ヘッダー:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

名前空間:

```cpp
namespace cppwebdriver
```

## クイックスタート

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

```cpp
enum class Browser {
    Firefox,
    Chrome,
    Edge
};
```

使用するブラウザー種別です。

- `Firefox`: Firefox / geckodriver
- `Chrome`: Chrome / chromedriver
- `Edge`: Edge / msedgedriver

補助関数:

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

## enum LocatorStrategy

```cpp
enum class LocatorStrategy {
    Id,
    Name,
    CssSelector,
    XPath,
    LinkText,
    PartialLinkText,
    TagName
};
```

要素検索方法を表します。通常は `By` のstatic関数から作成します。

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

`find_element` / `find_elements` に渡す検索条件です。

例:

```cpp
auto by_id = cppwebdriver::By::id("main");
auto by_css = cppwebdriver::By::css_selector("h1");
auto by_xpath = cppwebdriver::By::xpath("//h1");
```

## struct BrowserOptions

```cpp
struct BrowserOptions {
    Browser browser = Browser::Firefox;
    bool headless = true;
    std::filesystem::path browser_binary;
    std::vector<std::string> arguments;
};
```

- `browser`: 使用するブラウザー
- `headless`: `true` の場合、ブラウザー画面を表示しません
- `browser_binary`: ブラウザー本体のパス
- `arguments`: ブラウザーに渡す追加引数

## struct ServiceOptions

```cpp
struct ServiceOptions {
    bool auto_start = true;
    std::filesystem::path driver_executable;
    std::uint16_t port = 0;
    std::filesystem::path log_path;
    std::vector<std::string> arguments;
    std::chrono::milliseconds startup_timeout = std::chrono::seconds(15);
};
```

- `auto_start`: WebDriverサービスを自動起動するか
- `driver_executable`: WebDriver実行ファイルのパス
- `port`: WebDriverサービスのポート。`0` の場合は空きポートを自動選択
- `log_path`: WebDriverサービスの stdout / stderr ログ
- `arguments`: WebDriverサービスへ渡す追加引数
- `startup_timeout`: サービス起動待ち時間

## struct DebugOptions

```cpp
struct DebugOptions {
    bool enabled = false;
    bool dump_http = false;
    bool keep_driver_alive = false;
    std::filesystem::path log_path;
};
```

- `enabled`: デバッグログを有効化
- `dump_http`: WebDriver HTTP通信をログ出力
- `keep_driver_alive`: 終了時にWebDriverプロセスを残す
- `log_path`: HTTPログ出力先

## struct WebDriverConfig

```cpp
struct WebDriverConfig {
    BrowserOptions browser;
    ServiceOptions service;
    DebugOptions debug;
    std::chrono::milliseconds http_timeout = std::chrono::seconds(30);
};
```

WebDriver全体の設定です。

## class WebDriverError

```cpp
class WebDriverError : public std::runtime_error
```

WebDriver API がエラーを返した場合などに送出される例外です。

主なメソッド:

```cpp
int http_status() const noexcept;
const std::string& method() const noexcept;
const std::string& path() const noexcept;
const std::string& response_body() const noexcept;
```

## class WebElement

```cpp
class WebElement
```

DOM要素を表します。通常は `WebDriver::find_element` または `WebDriver::find_elements` から取得します。

主なメソッド:

```cpp
const std::string& id() const noexcept;
std::string text();
std::string attribute(std::string_view name);
void click();
void clear();
void send_keys(std::string_view text);
```

## class WebDriver

```cpp
class WebDriver
```

ブラウザーセッションを管理する中心クラスです。

作成:

```cpp
explicit WebDriver(WebDriverConfig config = {});
static WebDriver firefox(bool headless = true);
static WebDriver chrome(bool headless = true);
static WebDriver edge(bool headless = true);
```

ページ操作:

```cpp
void get(std::string_view url);
std::string current_url();
std::string title();
```

要素検索:

```cpp
WebElement find_element(const By& by);
std::vector<WebElement> find_elements(const By& by);
```

JavaScript実行:

```cpp
std::vector<std::string> execute_script_strings(std::string_view script);
```

戻り値が文字列配列になるJavaScriptを実行し、`std::vector<std::string>` として取得します。

例:

```cpp
auto values = driver.execute_script_strings(R"JS(
return [window.location.href, document.title];
)JS");
```

待機と終了:

```cpp
void set_implicit_wait(std::chrono::milliseconds timeout);
void quit();
bool active() const noexcept;
```

## WebDriver実行ファイルの探索

次の順で探索します。

1. `ServiceOptions::driver_executable`
2. 環境変数
   - Firefox: `GECKODRIVER`、`WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`、`WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`、`WEBDRIVER_EDGE_DRIVER`
3. カレントディレクトリ
4. `./drivers`
5. `PATH`
