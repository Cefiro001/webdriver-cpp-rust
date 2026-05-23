# rswebdriver API リファレンス

言語: [العربية](webdriver_api_reference.ar.md) | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | 日本語

対象crate:

```rust
use rswebdriver::*;
```

## クイックスタート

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

## enum Browser

```rust
pub enum Browser {
    Firefox,
    Chrome,
    Edge,
}
```

使用するブラウザー種別です。

主なメソッド:

```rust
pub fn as_webdriver_name(self) -> &'static str
pub fn driver_file_name(self) -> &'static str
```

## enum LocatorStrategy

```rust
pub enum LocatorStrategy {
    Id,
    Name,
    CssSelector,
    XPath,
    LinkText,
    PartialLinkText,
    TagName,
}
```

要素検索方法を表します。通常は `By` の関数から作成します。

## struct By

```rust
pub struct By {
    pub strategy: LocatorStrategy,
    pub value: String,
}
```

作成関数:

```rust
pub fn id(value: impl Into<String>) -> Self
pub fn name(value: impl Into<String>) -> Self
pub fn css_selector(value: impl Into<String>) -> Self
pub fn xpath(value: impl Into<String>) -> Self
pub fn link_text(value: impl Into<String>) -> Self
pub fn partial_link_text(value: impl Into<String>) -> Self
pub fn tag_name(value: impl Into<String>) -> Self
```

## struct BrowserOptions

```rust
pub struct BrowserOptions {
    pub browser: Browser,
    pub headless: bool,
    pub browser_binary: Option<PathBuf>,
    pub arguments: Vec<String>,
}
```

ブラウザー起動オプションです。

## struct ServiceOptions

```rust
pub struct ServiceOptions {
    pub auto_start: bool,
    pub driver_executable: Option<PathBuf>,
    pub port: Option<u16>,
    pub log_path: Option<PathBuf>,
    pub arguments: Vec<String>,
    pub startup_timeout: Duration,
}
```

WebDriverサービス起動オプションです。

## struct DebugOptions

```rust
pub struct DebugOptions {
    pub enabled: bool,
    pub dump_http: bool,
    pub keep_driver_alive: bool,
    pub log_path: Option<PathBuf>,
}
```

デバッグログ設定です。

## struct WebDriverConfig

```rust
pub struct WebDriverConfig {
    pub browser: BrowserOptions,
    pub service: ServiceOptions,
    pub debug: DebugOptions,
    pub http_timeout: Duration,
}
```

WebDriver全体の設定です。

## struct WebDriverError

```rust
pub struct WebDriverError
```

WebDriver APIエラーや通信エラーを表すエラー型です。

主なメソッド:

```rust
pub fn http_status(&self) -> Option<u16>
pub fn method(&self) -> Option<&str>
pub fn path(&self) -> Option<&str>
pub fn response_body(&self) -> Option<&str>
```

## struct WebElement

```rust
pub struct WebElement
```

DOM要素を表します。

主なメソッド:

```rust
pub fn id(&self) -> &str
pub fn text(&self) -> Result<String>
pub fn attribute(&self, name: &str) -> Result<String>
pub fn click(&self) -> Result<()>
pub fn clear(&self) -> Result<()>
pub fn send_keys(&self, text: &str) -> Result<()>
```

## struct WebDriver

```rust
pub struct WebDriver
```

ブラウザーセッションを管理する中心型です。

作成:

```rust
pub fn new(config: WebDriverConfig) -> Result<Self>
pub fn firefox(headless: bool) -> Result<Self>
pub fn chrome(headless: bool) -> Result<Self>
pub fn edge(headless: bool) -> Result<Self>
```

ページ操作:

```rust
pub fn get(&self, url: &str) -> Result<()>
pub fn current_url(&self) -> Result<String>
pub fn title(&self) -> Result<String>
```

要素検索:

```rust
pub fn find_element(&self, by: By) -> Result<WebElement>
pub fn find_elements(&self, by: By) -> Result<Vec<WebElement>>
```

JavaScript実行:

```rust
pub fn execute_script_strings(&self, script: &str) -> Result<Vec<String>>
```

戻り値が文字列配列になるJavaScriptを実行し、`Vec<String>` として取得します。

例:

```rust
let values = driver.execute_script_strings(
    "return [window.location.href, document.title];"
)?;
```

待機と終了:

```rust
pub fn set_implicit_wait(&self, timeout: Duration) -> Result<()>
pub fn quit(&self) -> Result<()>
pub fn active(&self) -> bool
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
