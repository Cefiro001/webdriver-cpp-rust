use std::collections::BTreeMap;
use std::env;
use std::error::Error;
use std::fmt;
use std::fs::{self, OpenOptions};
use std::io::{Read, Write};
use std::net::{TcpListener, TcpStream};
use std::path::{Path, PathBuf};
use std::process::{Child, Command, Stdio};
use std::sync::{Arc, Mutex};
use std::thread;
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

pub type Result<T> = std::result::Result<T, WebDriverError>;

const W3C_ELEMENT_KEY: &str = "element-6066-11e4-a52e-4f735466cecf";
const MAX_HTTP_BODY_BYTES: usize = 64 * 1024 * 1024;
const MAX_HTTP_RESPONSE_BYTES: usize = MAX_HTTP_BODY_BYTES + 1024 * 1024;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Browser {
    Firefox,
    Chrome,
    Edge,
}

impl Browser {
    pub fn as_webdriver_name(self) -> &'static str {
        match self {
            Browser::Firefox => "firefox",
            Browser::Chrome => "chrome",
            Browser::Edge => "MicrosoftEdge",
        }
    }

    pub fn driver_file_name(self) -> &'static str {
        match self {
            Browser::Firefox => {
                if cfg!(windows) {
                    "geckodriver.exe"
                } else {
                    "geckodriver"
                }
            }
            Browser::Chrome => {
                if cfg!(windows) {
                    "chromedriver.exe"
                } else {
                    "chromedriver"
                }
            }
            Browser::Edge => {
                if cfg!(windows) {
                    "msedgedriver.exe"
                } else {
                    "msedgedriver"
                }
            }
        }
    }
}

impl fmt::Display for Browser {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(self.as_webdriver_name())
    }
}

impl std::str::FromStr for Browser {
    type Err = WebDriverError;

    fn from_str(value: &str) -> Result<Self> {
        match value.to_ascii_lowercase().as_str() {
            "firefox" | "ff" => Ok(Browser::Firefox),
            "chrome" | "google-chrome" => Ok(Browser::Chrome),
            "edge" | "msedge" | "microsoftedge" => Ok(Browser::Edge),
            _ => Err(WebDriverError::new(format!("Unknown browser: {value}"))),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LocatorStrategy {
    Id,
    Name,
    CssSelector,
    XPath,
    LinkText,
    PartialLinkText,
    TagName,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct By {
    pub strategy: LocatorStrategy,
    pub value: String,
}

impl By {
    pub fn id(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::Id,
            value: value.into(),
        }
    }

    pub fn name(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::Name,
            value: value.into(),
        }
    }

    pub fn css_selector(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::CssSelector,
            value: value.into(),
        }
    }

    pub fn xpath(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::XPath,
            value: value.into(),
        }
    }

    pub fn link_text(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::LinkText,
            value: value.into(),
        }
    }

    pub fn partial_link_text(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::PartialLinkText,
            value: value.into(),
        }
    }

    pub fn tag_name(value: impl Into<String>) -> Self {
        Self {
            strategy: LocatorStrategy::TagName,
            value: value.into(),
        }
    }
}

#[derive(Debug, Clone)]
pub struct BrowserOptions {
    pub browser: Browser,
    pub headless: bool,
    pub browser_binary: Option<PathBuf>,
    pub arguments: Vec<String>,
}

impl Default for BrowserOptions {
    fn default() -> Self {
        Self {
            browser: Browser::Firefox,
            headless: true,
            browser_binary: None,
            arguments: Vec::new(),
        }
    }
}

#[derive(Debug, Clone)]
pub struct ServiceOptions {
    pub auto_start: bool,
    pub driver_executable: Option<PathBuf>,
    pub port: Option<u16>,
    pub log_path: Option<PathBuf>,
    pub arguments: Vec<String>,
    pub startup_timeout: Duration,
}

impl Default for ServiceOptions {
    fn default() -> Self {
        Self {
            auto_start: true,
            driver_executable: None,
            port: None,
            log_path: None,
            arguments: Vec::new(),
            startup_timeout: Duration::from_secs(15),
        }
    }
}

#[derive(Debug, Clone, Default)]
pub struct DebugOptions {
    pub enabled: bool,
    pub dump_http: bool,
    pub keep_driver_alive: bool,
    pub log_path: Option<PathBuf>,
}

#[derive(Debug, Clone)]
pub struct WebDriverConfig {
    pub browser: BrowserOptions,
    pub service: ServiceOptions,
    pub debug: DebugOptions,
    pub http_timeout: Duration,
}

impl Default for WebDriverConfig {
    fn default() -> Self {
        Self {
            browser: BrowserOptions::default(),
            service: ServiceOptions::default(),
            debug: DebugOptions::default(),
            http_timeout: Duration::from_secs(30),
        }
    }
}

#[derive(Debug, Clone)]
pub struct WebDriverError {
    message: String,
    http_status: Option<u16>,
    method: Option<String>,
    path: Option<String>,
    response_body: Option<String>,
}

impl WebDriverError {
    pub fn new(message: impl Into<String>) -> Self {
        Self {
            message: message.into(),
            http_status: None,
            method: None,
            path: None,
            response_body: None,
        }
    }

    pub fn protocol(
        message: impl Into<String>,
        http_status: u16,
        method: impl Into<String>,
        path: impl Into<String>,
        response_body: impl Into<String>,
    ) -> Self {
        Self {
            message: message.into(),
            http_status: Some(http_status),
            method: Some(method.into()),
            path: Some(path.into()),
            response_body: Some(response_body.into()),
        }
    }

    pub fn http_status(&self) -> Option<u16> {
        self.http_status
    }

    pub fn method(&self) -> Option<&str> {
        self.method.as_deref()
    }

    pub fn path(&self) -> Option<&str> {
        self.path.as_deref()
    }

    pub fn response_body(&self) -> Option<&str> {
        self.response_body.as_deref()
    }
}

impl fmt::Display for WebDriverError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(&self.message)
    }
}

impl Error for WebDriverError {}

impl From<std::io::Error> for WebDriverError {
    fn from(value: std::io::Error) -> Self {
        Self::new(value.to_string())
    }
}

impl From<std::num::ParseIntError> for WebDriverError {
    fn from(value: std::num::ParseIntError) -> Self {
        Self::new(value.to_string())
    }
}

#[derive(Debug, Clone)]
pub struct WebElement {
    inner: Arc<Mutex<Inner>>,
    id: String,
}

impl WebElement {
    pub fn id(&self) -> &str {
        &self.id
    }

    pub fn text(&self) -> Result<String> {
        let mut inner = lock_inner(&self.inner)?;
        inner.element_text(&self.id)
    }

    pub fn attribute(&self, name: &str) -> Result<String> {
        let mut inner = lock_inner(&self.inner)?;
        inner.element_attribute(&self.id, name)
    }

    pub fn click(&self) -> Result<()> {
        let mut inner = lock_inner(&self.inner)?;
        inner.element_click(&self.id)
    }

    pub fn clear(&self) -> Result<()> {
        let mut inner = lock_inner(&self.inner)?;
        inner.element_clear(&self.id)
    }

    pub fn send_keys(&self, text: &str) -> Result<()> {
        let mut inner = lock_inner(&self.inner)?;
        inner.element_send_keys(&self.id, text)
    }
}

#[derive(Debug, Clone)]
pub struct WebDriver {
    inner: Arc<Mutex<Inner>>,
}

impl WebDriver {
    pub fn new(config: WebDriverConfig) -> Result<Self> {
        Ok(Self {
            inner: Arc::new(Mutex::new(Inner::new(config)?)),
        })
    }

    pub fn firefox(headless: bool) -> Result<Self> {
        let config = WebDriverConfig {
            browser: BrowserOptions {
                browser: Browser::Firefox,
                headless,
                ..BrowserOptions::default()
            },
            ..WebDriverConfig::default()
        };
        Self::new(config)
    }

    pub fn chrome(headless: bool) -> Result<Self> {
        let config = WebDriverConfig {
            browser: BrowserOptions {
                browser: Browser::Chrome,
                headless,
                ..BrowserOptions::default()
            },
            ..WebDriverConfig::default()
        };
        Self::new(config)
    }

    pub fn edge(headless: bool) -> Result<Self> {
        let config = WebDriverConfig {
            browser: BrowserOptions {
                browser: Browser::Edge,
                headless,
                ..BrowserOptions::default()
            },
            ..WebDriverConfig::default()
        };
        Self::new(config)
    }

    pub fn get(&self, url: &str) -> Result<()> {
        let mut inner = lock_inner(&self.inner)?;
        inner.get(url)
    }

    pub fn current_url(&self) -> Result<String> {
        let mut inner = lock_inner(&self.inner)?;
        inner.current_url()
    }

    pub fn title(&self) -> Result<String> {
        let mut inner = lock_inner(&self.inner)?;
        inner.title()
    }

    pub fn find_element(&self, by: By) -> Result<WebElement> {
        let mut inner = lock_inner(&self.inner)?;
        let id = inner.find_element(&by)?;
        Ok(WebElement {
            inner: Arc::clone(&self.inner),
            id,
        })
    }

    pub fn find_elements(&self, by: By) -> Result<Vec<WebElement>> {
        let mut inner = lock_inner(&self.inner)?;
        let ids = inner.find_elements(&by)?;
        Ok(ids
            .into_iter()
            .map(|id| WebElement {
                inner: Arc::clone(&self.inner),
                id,
            })
            .collect())
    }

    pub fn execute_script_strings(&self, script: &str) -> Result<Vec<String>> {
        let mut inner = lock_inner(&self.inner)?;
        inner.execute_script_strings(script)
    }

    pub fn set_implicit_wait(&self, timeout: Duration) -> Result<()> {
        let mut inner = lock_inner(&self.inner)?;
        inner.set_implicit_wait(timeout)
    }

    pub fn quit(&self) -> Result<()> {
        let mut inner = lock_inner(&self.inner)?;
        inner.quit()
    }

    pub fn active(&self) -> bool {
        self.inner
            .lock()
            .map(|inner| inner.session_active)
            .unwrap_or(false)
    }
}

#[derive(Debug)]
struct Inner {
    config: WebDriverConfig,
    logger: Logger,
    _service: Option<DriverService>,
    http: HttpClient,
    session_id: String,
    session_active: bool,
}

impl Inner {
    fn new(config: WebDriverConfig) -> Result<Self> {
        let logger = Logger::new(&config.debug)?;
        let mut port = config.service.port;
        let mut service = None;

        if config.service.auto_start {
            let mut started = DriverService::new(
                &config.service,
                config.browser.browser,
                config.debug.keep_driver_alive,
                logger.clone(),
            );
            started.start()?;
            port = Some(started.port());
            service = Some(started);
        }

        let port = port.ok_or_else(|| {
            WebDriverError::new("ServiceOptions::port is required when auto_start is false.")
        })?;
        let http = HttpClient::new(
            "127.0.0.1".to_string(),
            port,
            config.http_timeout,
            logger.clone(),
        );
        let mut inner = Self {
            config,
            logger,
            _service: service,
            http,
            session_id: String::new(),
            session_active: false,
        };
        inner.wait_until_ready()?;
        inner.create_session()?;
        Ok(inner)
    }

    fn wait_until_ready(&mut self) -> Result<()> {
        let deadline = Instant::now() + self.config.service.startup_timeout;
        let mut last_error = String::new();
        while Instant::now() < deadline {
            match self.http.request("GET", "/status", "") {
                Ok(response) if response.status >= 200 && response.status < 500 => {
                    self.logger.log("WebDriver service is ready.");
                    return Ok(());
                }
                Ok(response) => last_error = format!("HTTP status {}", response.status),
                Err(error) => last_error = error.to_string(),
            }
            thread::sleep(Duration::from_millis(200));
        }
        Err(WebDriverError::new(format!(
            "Timed out waiting for WebDriver service. Last error: {last_error}"
        )))
    }

    fn create_session(&mut self) -> Result<()> {
        let payload = make_new_session_payload(&self.config.browser);
        let response = self.command("POST", "/session", Some(payload))?;
        let session_id = json_string_at(&response, &["value", "sessionId"])
            .or_else(|| json_string_at(&response, &["sessionId"]))
            .ok_or_else(|| {
                WebDriverError::new("New session response did not contain sessionId.")
            })?;
        self.session_id = session_id;
        self.session_active = true;
        self.logger
            .log(&format!("Created WebDriver session: {}", self.session_id));
        Ok(())
    }

    fn get(&mut self, url: &str) -> Result<()> {
        self.command(
            "POST",
            &self.session_path("/url"),
            Some(Json::object([("url", Json::string(url))])),
        )?;
        Ok(())
    }

    fn current_url(&mut self) -> Result<String> {
        let response = self.command("GET", &self.session_path("/url"), None)?;
        Ok(json_string_at(&response, &["value"]).unwrap_or_default())
    }

    fn title(&mut self) -> Result<String> {
        let response = self.command("GET", &self.session_path("/title"), None)?;
        Ok(json_string_at(&response, &["value"]).unwrap_or_default())
    }

    fn find_element(&mut self, by: &By) -> Result<String> {
        let (using, value) = protocol_locator(by);
        let response = self.command(
            "POST",
            &self.session_path("/element"),
            Some(Json::object([
                ("using", Json::string(using)),
                ("value", Json::string(value)),
            ])),
        )?;
        let value = response.get("value").ok_or_else(|| {
            WebDriverError::new("WebDriver response did not contain a value object.")
        })?;
        element_id_from_json(value)
    }

    fn find_elements(&mut self, by: &By) -> Result<Vec<String>> {
        let (using, value) = protocol_locator(by);
        let response = self.command(
            "POST",
            &self.session_path("/elements"),
            Some(Json::object([
                ("using", Json::string(using)),
                ("value", Json::string(value)),
            ])),
        )?;
        let values = response
            .get("value")
            .and_then(Json::as_array)
            .ok_or_else(|| {
                WebDriverError::new("WebDriver response did not contain an element array.")
            })?;
        values.iter().map(element_id_from_json).collect()
    }

    fn execute_script_strings(&mut self, script: &str) -> Result<Vec<String>> {
        let response = self.command(
            "POST",
            &self.session_path("/execute/sync"),
            Some(Json::object([
                ("script", Json::string(script)),
                ("args", Json::array([])),
            ])),
        )?;
        let values = response
            .get("value")
            .and_then(Json::as_array)
            .ok_or_else(|| {
                WebDriverError::new("WebDriver script response did not contain a string array.")
            })?;

        values
            .iter()
            .map(|value| {
                value.as_str().map(ToOwned::to_owned).ok_or_else(|| {
                    WebDriverError::new("WebDriver script response contained a non-string value.")
                })
            })
            .collect()
    }

    fn element_text(&mut self, element_id: &str) -> Result<String> {
        let response = self.command("GET", &self.element_path(element_id, "/text"), None)?;
        Ok(json_string_at(&response, &["value"]).unwrap_or_default())
    }

    fn element_attribute(&mut self, element_id: &str, name: &str) -> Result<String> {
        let path = self.element_path(
            element_id,
            &format!("/attribute/{}", percent_encode_path_segment(name)),
        );
        let response = self.command("GET", &path, None)?;
        Ok(json_string_at(&response, &["value"]).unwrap_or_default())
    }

    fn element_click(&mut self, element_id: &str) -> Result<()> {
        self.command(
            "POST",
            &self.element_path(element_id, "/click"),
            Some(Json::object([])),
        )?;
        Ok(())
    }

    fn element_clear(&mut self, element_id: &str) -> Result<()> {
        self.command(
            "POST",
            &self.element_path(element_id, "/clear"),
            Some(Json::object([])),
        )?;
        Ok(())
    }

    fn element_send_keys(&mut self, element_id: &str, text: &str) -> Result<()> {
        self.command(
            "POST",
            &self.element_path(element_id, "/value"),
            Some(Json::object([("text", Json::string(text))])),
        )?;
        Ok(())
    }

    fn set_implicit_wait(&mut self, timeout: Duration) -> Result<()> {
        self.command(
            "POST",
            &self.session_path("/timeouts"),
            Some(Json::object([(
                "implicit",
                Json::number(timeout.as_millis() as f64),
            )])),
        )?;
        Ok(())
    }

    fn quit(&mut self) -> Result<()> {
        if !self.session_active {
            return Ok(());
        }
        let path = self.session_path("");
        match self.command("DELETE", &path, None) {
            Ok(_) => {
                self.session_active = false;
                Ok(())
            }
            Err(error) => {
                self.session_active = false;
                Err(error)
            }
        }
    }

    fn command(&mut self, method: &str, path: &str, payload: Option<Json>) -> Result<Json> {
        let body = payload.map(|json| json.dump()).unwrap_or_default();
        let response = self.http.request(method, path, &body)?;
        let parsed = if response.body.is_empty() {
            Json::Null
        } else {
            JsonParser::new(&response.body).parse().map_err(|error| {
                WebDriverError::protocol(
                    format!("Failed to parse WebDriver JSON response: {error}"),
                    response.status,
                    method,
                    path,
                    response.body.clone(),
                )
            })?
        };

        if !(200..300).contains(&response.status) {
            return Err(WebDriverError::protocol(
                webdriver_error_message(&parsed, response.status, method, path),
                response.status,
                method,
                path,
                response.body,
            ));
        }
        Ok(parsed)
    }

    fn session_path(&self, suffix: &str) -> String {
        format!(
            "/session/{}{}",
            percent_encode_path_segment(&self.session_id),
            suffix
        )
    }

    fn element_path(&self, element_id: &str, suffix: &str) -> String {
        self.session_path(&format!(
            "/element/{}{}",
            percent_encode_path_segment(element_id),
            suffix
        ))
    }
}

impl Drop for Inner {
    fn drop(&mut self) {
        let _ = self.quit();
    }
}

fn lock_inner(inner: &Arc<Mutex<Inner>>) -> Result<std::sync::MutexGuard<'_, Inner>> {
    inner
        .lock()
        .map_err(|_| WebDriverError::new("WebDriver internal lock was poisoned."))
}

#[derive(Debug, Clone)]
struct Logger {
    options: DebugOptions,
}

impl Logger {
    fn new(options: &DebugOptions) -> Result<Self> {
        if options.enabled {
            let path = options
                .log_path
                .clone()
                .unwrap_or_else(|| PathBuf::from("webdriver-http.log"));
            if let Some(parent) = path
                .parent()
                .filter(|parent| !parent.as_os_str().is_empty())
            {
                fs::create_dir_all(parent)?;
            }
        }
        Ok(Self {
            options: options.clone(),
        })
    }

    fn log(&self, message: &str) {
        if !self.options.enabled {
            return;
        }
        let path = self
            .options
            .log_path
            .clone()
            .unwrap_or_else(|| PathBuf::from("webdriver-http.log"));
        if let Ok(mut file) = OpenOptions::new().create(true).append(true).open(path) {
            let _ = writeln!(file, "[{}] {}", now_for_log(), message);
        } else {
            eprintln!("[{}] {}", now_for_log(), message);
        }
    }

    fn http(&self, message: &str) {
        if self.options.dump_http {
            self.log(message);
        }
    }
}

#[derive(Debug)]
struct DriverService {
    options: ServiceOptions,
    browser: Browser,
    keep_alive: bool,
    logger: Logger,
    port: u16,
    child: Option<Child>,
}

impl DriverService {
    fn new(options: &ServiceOptions, browser: Browser, keep_alive: bool, logger: Logger) -> Self {
        Self {
            options: options.clone(),
            browser,
            keep_alive,
            logger,
            port: 0,
            child: None,
        }
    }

    fn start(&mut self) -> Result<()> {
        let executable =
            resolve_driver_executable(self.browser, self.options.driver_executable.as_deref())?;
        self.port = self.options.port.unwrap_or(reserve_free_port()?);

        let mut args = Vec::new();
        match self.browser {
            Browser::Firefox => {
                args.push("--port".to_string());
                args.push(self.port.to_string());
            }
            Browser::Chrome | Browser::Edge => {
                args.push(format!("--port={}", self.port));
            }
        }
        args.extend(self.options.arguments.iter().cloned());

        let mut command = Command::new(&executable);
        command.args(&args);

        if let Some(log_path) = &self.options.log_path {
            if let Some(parent) = log_path
                .parent()
                .filter(|parent| !parent.as_os_str().is_empty())
            {
                fs::create_dir_all(parent)?;
            }
            let log = OpenOptions::new()
                .create(true)
                .append(true)
                .open(log_path)?;
            let log2 = log.try_clone()?;
            command.stdout(Stdio::from(log));
            command.stderr(Stdio::from(log2));
        } else {
            command.stdout(Stdio::null());
            command.stderr(Stdio::null());
        }

        self.logger.log(&format!(
            "Starting WebDriver service: {} {}",
            executable.display(),
            args.join(" ")
        ));
        let child = command.spawn().map_err(|error| {
            WebDriverError::new(format!(
                "Failed to start WebDriver service '{}': {error}",
                executable.display()
            ))
        })?;
        self.child = Some(child);
        Ok(())
    }

    fn port(&self) -> u16 {
        self.port
    }
}

impl Drop for DriverService {
    fn drop(&mut self) {
        if self.keep_alive {
            return;
        }
        if let Some(mut child) = self.child.take()
            && let Ok(None) = child.try_wait()
        {
            let _ = child.kill();
            let _ = child.wait();
        }
    }
}

#[derive(Debug)]
struct HttpClient {
    host: String,
    port: u16,
    timeout: Duration,
    logger: Logger,
}

impl HttpClient {
    fn new(host: String, port: u16, timeout: Duration, logger: Logger) -> Self {
        Self {
            host,
            port,
            timeout,
            logger,
        }
    }

    fn request(&self, method: &str, path: &str, body: &str) -> Result<HttpResponse> {
        if body.len() > MAX_HTTP_BODY_BYTES {
            return Err(WebDriverError::new("HTTP request body is too large."));
        }

        self.logger.http(&format!(
            "HTTP -> {method} {path}{}",
            if body.is_empty() {
                String::new()
            } else {
                format!(" {body}")
            }
        ));

        let mut stream = TcpStream::connect((self.host.as_str(), self.port))?;
        stream.set_read_timeout(Some(self.timeout))?;
        stream.set_write_timeout(Some(self.timeout))?;

        let request = format!(
            "{method} {path} HTTP/1.1\r\nHost: {}:{}\r\nContent-Type: application/json\r\nAccept: application/json\r\nConnection: close\r\nContent-Length: {}\r\n\r\n{}",
            self.host,
            self.port,
            body.len(),
            body
        );
        stream.write_all(request.as_bytes())?;
        stream.flush()?;

        let raw = read_http_response(&mut stream)?;
        let response = parse_http_response(&raw)?;
        self.logger.http(&format!(
            "HTTP <- {}{}",
            response.status,
            if response.body.is_empty() {
                String::new()
            } else {
                format!(" {}", response.body)
            }
        ));
        Ok(response)
    }
}

#[derive(Debug)]
struct HttpResponse {
    status: u16,
    body: String,
}

#[derive(Debug, Clone)]
enum Json {
    Null,
    Bool(bool),
    Number(f64),
    String(String),
    Array(Vec<Json>),
    Object(BTreeMap<String, Json>),
}

impl Json {
    fn string(value: impl Into<String>) -> Self {
        Self::String(value.into())
    }

    fn number(value: f64) -> Self {
        Self::Number(value)
    }

    fn array(values: impl IntoIterator<Item = Json>) -> Self {
        Self::Array(values.into_iter().collect())
    }

    fn object<const N: usize>(values: [(&str, Json); N]) -> Self {
        let mut object = BTreeMap::new();
        for (key, value) in values {
            object.insert(key.to_string(), value);
        }
        Self::Object(object)
    }

    fn get(&self, key: &str) -> Option<&Json> {
        match self {
            Json::Object(object) => object.get(key),
            _ => None,
        }
    }

    fn as_str(&self) -> Option<&str> {
        match self {
            Json::String(value) => Some(value),
            _ => None,
        }
    }

    fn as_array(&self) -> Option<&[Json]> {
        match self {
            Json::Array(values) => Some(values),
            _ => None,
        }
    }

    fn dump(&self) -> String {
        match self {
            Json::Null => "null".to_string(),
            Json::Bool(value) => value.to_string(),
            Json::Number(value) => {
                if value.fract() == 0.0 {
                    format!("{}", *value as i64)
                } else {
                    value.to_string()
                }
            }
            Json::String(value) => json_escape(value),
            Json::Array(values) => {
                let body = values.iter().map(Json::dump).collect::<Vec<_>>().join(",");
                format!("[{body}]")
            }
            Json::Object(object) => {
                let body = object
                    .iter()
                    .map(|(key, value)| format!("{}:{}", json_escape(key), value.dump()))
                    .collect::<Vec<_>>()
                    .join(",");
                format!("{{{body}}}")
            }
        }
    }
}

struct JsonParser<'a> {
    input: &'a [u8],
    pos: usize,
}

impl<'a> JsonParser<'a> {
    fn new(input: &'a str) -> Self {
        Self {
            input: input.as_bytes(),
            pos: 0,
        }
    }

    fn parse(mut self) -> Result<Json> {
        self.skip_ws();
        let value = self.parse_value()?;
        self.skip_ws();
        if self.pos != self.input.len() {
            return Err(WebDriverError::new(format!(
                "Unexpected trailing JSON characters at offset {}.",
                self.pos
            )));
        }
        Ok(value)
    }

    fn parse_value(&mut self) -> Result<Json> {
        self.skip_ws();
        let Some(ch) = self.peek() else {
            return Err(self.error("Unexpected end of JSON."));
        };
        match ch {
            b'"' => Ok(Json::String(self.parse_string()?)),
            b'{' => self.parse_object(),
            b'[' => self.parse_array(),
            b'-' | b'0'..=b'9' => self.parse_number(),
            b't' => {
                self.expect_literal("true")?;
                Ok(Json::Bool(true))
            }
            b'f' => {
                self.expect_literal("false")?;
                Ok(Json::Bool(false))
            }
            b'n' => {
                self.expect_literal("null")?;
                Ok(Json::Null)
            }
            _ => Err(self.error("Unexpected JSON token.")),
        }
    }

    fn parse_object(&mut self) -> Result<Json> {
        self.expect(b'{')?;
        let mut object = BTreeMap::new();
        self.skip_ws();
        if self.try_consume(b'}') {
            return Ok(Json::Object(object));
        }
        loop {
            self.skip_ws();
            let key = self.parse_string()?;
            self.skip_ws();
            self.expect(b':')?;
            let value = self.parse_value()?;
            object.insert(key, value);
            self.skip_ws();
            if self.try_consume(b'}') {
                break;
            }
            self.expect(b',')?;
        }
        Ok(Json::Object(object))
    }

    fn parse_array(&mut self) -> Result<Json> {
        self.expect(b'[')?;
        let mut array = Vec::new();
        self.skip_ws();
        if self.try_consume(b']') {
            return Ok(Json::Array(array));
        }
        loop {
            array.push(self.parse_value()?);
            self.skip_ws();
            if self.try_consume(b']') {
                break;
            }
            self.expect(b',')?;
        }
        Ok(Json::Array(array))
    }

    fn parse_number(&mut self) -> Result<Json> {
        let start = self.pos;
        if self.peek() == Some(b'-') {
            self.pos += 1;
        }
        self.consume_digits()?;
        if self.peek() == Some(b'.') {
            self.pos += 1;
            self.consume_digits()?;
        }
        if matches!(self.peek(), Some(b'e') | Some(b'E')) {
            self.pos += 1;
            if matches!(self.peek(), Some(b'+') | Some(b'-')) {
                self.pos += 1;
            }
            self.consume_digits()?;
        }
        let text = std::str::from_utf8(&self.input[start..self.pos])
            .map_err(|error| WebDriverError::new(error.to_string()))?;
        let value = text
            .parse::<f64>()
            .map_err(|error| WebDriverError::new(error.to_string()))?;
        Ok(Json::Number(value))
    }

    fn parse_string(&mut self) -> Result<String> {
        self.expect(b'"')?;
        let mut output = Vec::new();
        while let Some(ch) = self.next() {
            match ch {
                b'"' => {
                    return String::from_utf8(output)
                        .map_err(|error| WebDriverError::new(error.to_string()));
                }
                b'\\' => {
                    let escaped = self
                        .next()
                        .ok_or_else(|| self.error("Invalid JSON string escape."))?;
                    match escaped {
                        b'"' => output.push(b'"'),
                        b'\\' => output.push(b'\\'),
                        b'/' => output.push(b'/'),
                        b'b' => output.push(0x08),
                        b'f' => output.push(0x0c),
                        b'n' => output.push(b'\n'),
                        b'r' => output.push(b'\r'),
                        b't' => output.push(b'\t'),
                        b'u' => {
                            let mut codepoint = self.parse_hex4()?;
                            if (0xD800..=0xDBFF).contains(&codepoint) {
                                let save = self.pos;
                                if self.try_consume(b'\\') && self.try_consume(b'u') {
                                    let low = self.parse_hex4()?;
                                    if (0xDC00..=0xDFFF).contains(&low) {
                                        codepoint =
                                            0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                                    } else {
                                        self.pos = save;
                                    }
                                } else {
                                    self.pos = save;
                                }
                            }
                            let Some(ch) = char::from_u32(codepoint) else {
                                return Err(self.error("Invalid Unicode codepoint."));
                            };
                            let mut encoded = [0; 4];
                            output.extend_from_slice(ch.encode_utf8(&mut encoded).as_bytes());
                        }
                        _ => return Err(self.error("Invalid JSON string escape.")),
                    }
                }
                _ => output.push(ch),
            }
        }
        Err(self.error("Unterminated JSON string."))
    }

    fn parse_hex4(&mut self) -> Result<u32> {
        if self.pos + 4 > self.input.len() {
            return Err(self.error("Invalid Unicode escape."));
        }
        let mut value = 0u32;
        for _ in 0..4 {
            let ch = self.next().unwrap();
            value <<= 4;
            value += match ch {
                b'0'..=b'9' => (ch - b'0') as u32,
                b'a'..=b'f' => (ch - b'a' + 10) as u32,
                b'A'..=b'F' => (ch - b'A' + 10) as u32,
                _ => return Err(self.error("Invalid Unicode escape.")),
            };
        }
        Ok(value)
    }

    fn consume_digits(&mut self) -> Result<()> {
        let start = self.pos;
        while matches!(self.peek(), Some(b'0'..=b'9')) {
            self.pos += 1;
        }
        if self.pos == start {
            return Err(self.error("Expected digits."));
        }
        Ok(())
    }

    fn expect_literal(&mut self, literal: &str) -> Result<()> {
        let bytes = literal.as_bytes();
        if self.input.get(self.pos..self.pos + bytes.len()) == Some(bytes) {
            self.pos += bytes.len();
            Ok(())
        } else {
            Err(self.error("Unexpected JSON literal."))
        }
    }

    fn expect(&mut self, expected: u8) -> Result<()> {
        if self.try_consume(expected) {
            Ok(())
        } else {
            Err(self.error(&format!("Expected '{}'.", expected as char)))
        }
    }

    fn try_consume(&mut self, expected: u8) -> bool {
        if self.peek() == Some(expected) {
            self.pos += 1;
            true
        } else {
            false
        }
    }

    fn skip_ws(&mut self) {
        while matches!(self.peek(), Some(b' ' | b'\n' | b'\r' | b'\t')) {
            self.pos += 1;
        }
    }

    fn peek(&self) -> Option<u8> {
        self.input.get(self.pos).copied()
    }

    fn next(&mut self) -> Option<u8> {
        let ch = self.peek()?;
        self.pos += 1;
        Some(ch)
    }

    fn error(&self, message: &str) -> WebDriverError {
        WebDriverError::new(format!("{message} JSON offset={}", self.pos))
    }
}

fn make_new_session_payload(options: &BrowserOptions) -> Json {
    let mut always_match = BTreeMap::new();
    always_match.insert(
        "browserName".to_string(),
        Json::string(options.browser.as_webdriver_name()),
    );
    let options_key = match options.browser {
        Browser::Firefox => "moz:firefoxOptions",
        Browser::Chrome => "goog:chromeOptions",
        Browser::Edge => "ms:edgeOptions",
    };
    always_match.insert(options_key.to_string(), make_browser_options(options));

    Json::object([(
        "capabilities",
        Json::object([("alwaysMatch", Json::Object(always_match))]),
    )])
}

fn make_browser_options(options: &BrowserOptions) -> Json {
    let mut args = options.arguments.clone();
    if options.headless {
        match options.browser {
            Browser::Firefox => args.push("-headless".to_string()),
            Browser::Chrome | Browser::Edge => args.push("--headless=new".to_string()),
        }
    }

    let mut object = BTreeMap::new();
    object.insert(
        "args".to_string(),
        Json::array(args.into_iter().map(Json::string)),
    );
    if let Some(binary) = &options.browser_binary {
        object.insert(
            "binary".to_string(),
            Json::string(binary.to_string_lossy().into_owned()),
        );
    }
    Json::Object(object)
}

fn protocol_locator(by: &By) -> (String, String) {
    match by.strategy {
        LocatorStrategy::Id => (
            "css selector".to_string(),
            format!("#{}", css_escape_identifier(&by.value)),
        ),
        LocatorStrategy::Name => (
            "css selector".to_string(),
            format!("[name={}]", css_string_literal(&by.value)),
        ),
        LocatorStrategy::CssSelector => ("css selector".to_string(), by.value.clone()),
        LocatorStrategy::XPath => ("xpath".to_string(), by.value.clone()),
        LocatorStrategy::LinkText => ("link text".to_string(), by.value.clone()),
        LocatorStrategy::PartialLinkText => ("partial link text".to_string(), by.value.clone()),
        LocatorStrategy::TagName => ("tag name".to_string(), by.value.clone()),
    }
}

fn element_id_from_json(value: &Json) -> Result<String> {
    json_string_at(value, &[W3C_ELEMENT_KEY])
        .or_else(|| json_string_at(value, &["ELEMENT"]))
        .ok_or_else(|| WebDriverError::new("WebDriver response did not contain an element id."))
}

fn json_string_at(json: &Json, path: &[&str]) -> Option<String> {
    let mut cursor = json;
    for key in path {
        cursor = cursor.get(key)?;
    }
    cursor.as_str().map(ToOwned::to_owned)
}

fn webdriver_error_message(body: &Json, status: u16, method: &str, path: &str) -> String {
    let message = json_string_at(body, &["value", "message"])
        .or_else(|| json_string_at(body, &["message"]))
        .unwrap_or_else(|| "WebDriver request failed.".to_string());
    let message = if let Some(error) = json_string_at(body, &["value", "error"]) {
        format!("{error}: {message}")
    } else {
        message
    };
    format!("{method} {path} returned HTTP {status}: {message}")
}

fn resolve_driver_executable(browser: Browser, configured: Option<&Path>) -> Result<PathBuf> {
    if let Some(path) = configured {
        if path.exists() {
            return Ok(path.to_path_buf());
        }
        return Err(WebDriverError::new(format!(
            "Configured WebDriver executable was not found: {}",
            path.display()
        )));
    }

    let env_names: &[&str] = match browser {
        Browser::Firefox => &["GECKODRIVER", "WEBDRIVER_FIREFOX_DRIVER"],
        Browser::Chrome => &["CHROMEDRIVER", "WEBDRIVER_CHROME_DRIVER"],
        Browser::Edge => &["MSEDGEDRIVER", "WEBDRIVER_EDGE_DRIVER"],
    };
    for name in env_names {
        if let Some(value) = env::var_os(name) {
            let path = PathBuf::from(value);
            if path.exists() {
                return Ok(path);
            }
        }
    }

    let file_name = browser.driver_file_name();
    for candidate in [
        env::current_dir()?.join(file_name),
        env::current_dir()?.join("drivers").join(file_name),
    ] {
        if candidate.exists() {
            return Ok(candidate);
        }
    }

    if let Some(found) = search_path(file_name) {
        return Ok(found);
    }

    Err(WebDriverError::new(format!(
        "WebDriver executable was not found. Put {file_name} on PATH, place it in ./drivers, or set driver_executable."
    )))
}

fn search_path(file_name: &str) -> Option<PathBuf> {
    let path_env = env::var_os("PATH")?;
    for directory in env::split_paths(&path_env) {
        let candidate = directory.join(file_name);
        if candidate.exists() {
            return Some(candidate);
        }
    }
    None
}

fn reserve_free_port() -> Result<u16> {
    let listener = TcpListener::bind(("127.0.0.1", 0))?;
    Ok(listener.local_addr()?.port())
}

fn read_http_response(stream: &mut TcpStream) -> Result<Vec<u8>> {
    let mut raw = Vec::new();
    let mut buffer = [0u8; 8192];
    loop {
        let read = stream.read(&mut buffer)?;
        if read == 0 {
            break;
        }
        if raw.len() > MAX_HTTP_RESPONSE_BYTES - read {
            return Err(WebDriverError::new("HTTP response is too large."));
        }
        raw.extend_from_slice(&buffer[..read]);
    }
    Ok(raw)
}

fn parse_http_response(raw: &[u8]) -> Result<HttpResponse> {
    let Some(header_end) = find_bytes(raw, b"\r\n\r\n") else {
        return Err(WebDriverError::new(
            "HTTP response did not contain headers.",
        ));
    };
    let headers = std::str::from_utf8(&raw[..header_end])
        .map_err(|error| WebDriverError::new(error.to_string()))?;
    let mut body_bytes = raw[header_end + 4..].to_vec();

    let mut lines = headers.lines();
    let status_line = lines
        .next()
        .ok_or_else(|| WebDriverError::new("HTTP response had no status line."))?;
    let status = status_line
        .split_whitespace()
        .nth(1)
        .ok_or_else(|| WebDriverError::new("HTTP response had an invalid status line."))?
        .parse::<u16>()?;

    let mut header_map = BTreeMap::new();
    for line in lines {
        if let Some((name, value)) = line.split_once(':') {
            header_map.insert(name.trim().to_ascii_lowercase(), value.trim().to_string());
        }
    }

    if header_map
        .get("transfer-encoding")
        .is_some_and(|value| value.to_ascii_lowercase().contains("chunked"))
    {
        body_bytes = decode_chunked_body(&body_bytes)?;
    } else if let Some(length) = header_map.get("content-length") {
        let length = length.parse::<usize>()?;
        if length > MAX_HTTP_BODY_BYTES {
            return Err(WebDriverError::new("HTTP response body is too large."));
        }
        if body_bytes.len() < length {
            return Err(WebDriverError::new(
                "HTTP response body is shorter than Content-Length.",
            ));
        }
        if body_bytes.len() > length {
            body_bytes.truncate(length);
        }
    }
    if body_bytes.len() > MAX_HTTP_BODY_BYTES {
        return Err(WebDriverError::new("HTTP response body is too large."));
    }

    let body =
        String::from_utf8(body_bytes).map_err(|error| WebDriverError::new(error.to_string()))?;
    Ok(HttpResponse { status, body })
}

fn decode_chunked_body(body: &[u8]) -> Result<Vec<u8>> {
    let mut decoded = Vec::new();
    let mut pos = 0usize;
    while pos < body.len() {
        let Some(line_end) = find_bytes(&body[pos..], b"\r\n").map(|index| pos + index) else {
            return Err(WebDriverError::new("Invalid chunked HTTP body."));
        };
        let size_bytes = &body[pos..line_end];
        let size_bytes = if let Some(semicolon) = size_bytes.iter().position(|byte| *byte == b';') {
            &size_bytes[..semicolon]
        } else {
            size_bytes
        };
        let size_text = std::str::from_utf8(size_bytes)
            .map_err(|error| WebDriverError::new(error.to_string()))?
            .trim();
        if size_text.is_empty() {
            return Err(WebDriverError::new("Invalid chunked HTTP body."));
        }
        let size = usize::from_str_radix(size_text, 16)?;
        pos = line_end
            .checked_add(2)
            .ok_or_else(|| WebDriverError::new("Invalid chunked HTTP body."))?;
        if size == 0 {
            break;
        }
        let end = pos
            .checked_add(size)
            .ok_or_else(|| WebDriverError::new("Invalid chunked HTTP body."))?;
        if end > body.len() {
            return Err(WebDriverError::new("Truncated chunked HTTP body."));
        }
        if size > MAX_HTTP_BODY_BYTES || decoded.len() > MAX_HTTP_BODY_BYTES - size {
            return Err(WebDriverError::new("HTTP response body is too large."));
        }
        decoded.extend_from_slice(&body[pos..end]);
        pos = end;
        let crlf_end = pos
            .checked_add(2)
            .ok_or_else(|| WebDriverError::new("Invalid chunked HTTP body."))?;
        if body.get(pos..crlf_end) == Some(b"\r\n") {
            pos = crlf_end;
        } else {
            return Err(WebDriverError::new("Invalid chunked HTTP body."));
        }
    }
    Ok(decoded)
}

fn find_bytes(haystack: &[u8], needle: &[u8]) -> Option<usize> {
    if needle.is_empty() {
        return Some(0);
    }
    haystack
        .windows(needle.len())
        .position(|window| window == needle)
}

fn json_escape(value: &str) -> String {
    let mut output = String::from("\"");
    for ch in value.chars() {
        match ch {
            '"' => output.push_str("\\\""),
            '\\' => output.push_str("\\\\"),
            '\n' => output.push_str("\\n"),
            '\r' => output.push_str("\\r"),
            '\t' => output.push_str("\\t"),
            '\u{0008}' => output.push_str("\\b"),
            '\u{000c}' => output.push_str("\\f"),
            ch if ch < '\u{0020}' => output.push_str(&format!("\\u{:04X}", ch as u32)),
            ch => output.push(ch),
        }
    }
    output.push('"');
    output
}

fn percent_encode_path_segment(value: &str) -> String {
    let mut output = String::new();
    for byte in value.bytes() {
        let unreserved = byte.is_ascii_alphanumeric() || matches!(byte, b'-' | b'_' | b'.' | b'~');
        if unreserved {
            output.push(byte as char);
        } else {
            output.push_str(&format!("%{byte:02X}"));
        }
    }
    output
}

fn css_string_literal(value: &str) -> String {
    let mut output = String::from("\"");
    for ch in value.chars() {
        match ch {
            '"' | '\\' => {
                output.push('\\');
                output.push(ch);
            }
            ch if ch < '\u{0020}' => output.push_str(&format!("\\{:X} ", ch as u32)),
            ch => output.push(ch),
        }
    }
    output.push('"');
    output
}

fn css_escape_identifier(value: &str) -> String {
    let mut output = String::new();
    for (index, byte) in value.bytes().enumerate() {
        let ascii_letter = byte.is_ascii_alphabetic();
        let digit = byte.is_ascii_digit();
        let safe = ascii_letter || digit || matches!(byte, b'_' | b'-');
        if safe && !(index == 0 && digit) {
            output.push(byte as char);
        } else {
            output.push_str(&format!("\\{byte:X} "));
        }
    }
    output
}

fn now_for_log() -> String {
    match SystemTime::now().duration_since(UNIX_EPOCH) {
        Ok(duration) => duration.as_secs().to_string(),
        Err(_) => "0".to_string(),
    }
}
