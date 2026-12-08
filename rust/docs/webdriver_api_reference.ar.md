# مرجع واجهة rswebdriver البرمجية

اللغات: العربية | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

Crate:

```rust
use rswebdriver::*;
```

يسرد هذا المستند الواجهة العامة لحزمة Rust `rswebdriver`.

## بداية سريعة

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

## الاسم المستعار Result

`pub type Result<T> = std::result::Result<T, WebDriverError>;`

## enum Browser

نوع المتصفح: `Firefox`, `Chrome`, `Edge`.

| العضو | الوصف |
| --- | --- |
| `as_webdriver_name()` | يرجع `firefox` أو `chrome` أو `MicrosoftEdge`. |
| `driver_file_name()` | يرجع اسم ملف برنامج التشغيل المناسب للمنصة. |
| `FromStr` | يقبل `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`. |
| `Display` | يكتب اسم capability الخاص بـ WebDriver. |

## enum LocatorStrategy

استراتيجية البحث عن العناصر: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`. غالبا يفضل استخدام دوال الإنشاء في `By`.

## struct By

يحتوي `By` على الحقلين العامين `strategy: LocatorStrategy` و`value: String`. يمرر إلى `find_element` و`find_elements`.

| الدالة | الوصف |
| --- | --- |
| `By::id(value)` | البحث حسب خاصية HTML `id`. |
| `By::name(value)` | البحث حسب خاصية HTML `name`. |
| `By::css_selector(value)` | البحث باستخدام محدد CSS. |
| `By::xpath(value)` | البحث باستخدام XPath. |
| `By::link_text(value)` | البحث عن رابط بنص مطابق تماما. |
| `By::partial_link_text(value)` | البحث عن رابط بجزء من النص. |
| `By::tag_name(value)` | البحث حسب اسم وسم HTML. |

## struct BrowserOptions

| الحقل | الافتراضي | الوصف |
| --- | --- | --- |
| `browser` | `Browser::Firefox` | المتصفح المراد تشغيله. |
| `headless` | `true` | تشغيل المتصفح دون نافذة مرئية. |
| `browser_binary` | `None` | مسار صريح لملف المتصفح التنفيذي. |
| `arguments` | فارغ | وسائط تشغيل إضافية للمتصفح. |

## struct ServiceOptions

| الحقل | الافتراضي | الوصف |
| --- | --- | --- |
| `auto_start` | `true` | يشغل خدمة WebDriver تلقائيا. |
| `driver_executable` | `None` | مسار صريح لملف برنامج التشغيل. |
| `port` | `None` | يختار منفذا حرا عند التشغيل التلقائي. مطلوب إذا كان `auto_start` يساوي `false`. |
| `log_path` | `None` | وجهة سجلات stdout/stderr للخدمة. |
| `arguments` | فارغ | وسائط إضافية تمرر إلى خدمة برنامج التشغيل. |
| `startup_timeout` | `15 ثانية` | أقصى مدة انتظار لبدء الخدمة. |

## struct DebugOptions

| الحقل | الافتراضي | الوصف |
| --- | --- | --- |
| `enabled` | `false` | تفعيل سجلات التصحيح. |
| `dump_http` | `false` | يسجل طريقة HTTP ورمز الحالة وأحجام أجسام الرسائل فقط. |
| `keep_driver_alive` | `false` | عدم إنهاء عملية برنامج التشغيل بالقوة عند الإغلاق. |
| `log_path` | `None` | مسار سجل HTTP. عند الفراغ يستخدم `webdriver-http.log`. |

## struct WebDriverConfig

الإعداد العام الذي يحتوي على `browser` و`service` و`debug` و`http_timeout`.

## struct WebDriverError

نوع الخطأ المستخدم في الحزمة.

| العضو | الوصف |
| --- | --- |
| `new(message)` | ينشئ خطأ عاما. |
| `protocol(message, status, method, path, body)` | ينشئ خطأ يحتوي تفاصيل WebDriver HTTP. |
| `http_status()` | يرجع رمز حالة HTTP الاختياري. |
| `method()` | يرجع طريقة HTTP الاختيارية. |
| `path()` | يرجع مسار WebDriver API الاختياري. |
| `response_body()` | يرجع نص الاستجابة الخام الاختياري. |

## struct WebElement

يمثل عنصر DOM واحدا يرجعه `find_element` أو `find_elements`.

| العضو | الوصف |
| --- | --- |
| `id()` | يرجع معرف عنصر WebDriver الداخلي. |
| `text()` | يرجع النص المرئي كسلسلة UTF-8. |
| `attribute(name)` | يرجع قيمة خاصية. |
| `click()` | ينقر على العنصر. |
| `clear()` | يمسح عنصر إدخال. |
| `send_keys(text)` | يرسل نص UTF-8 إلى عنصر إدخال. |

## struct WebDriver

يدير جلسة المتصفح. يمكن نسخ `WebDriver` بعملية clone، وتشترك النسخ في الجلسة نفسها.

| العضو | الوصف |
| --- | --- |
| `new(config)` | يشغل الخدمة حسب الإعداد وينشئ جلسة متصفح. |
| `firefox(headless)` | ينشئ جلسة Firefox. |
| `chrome(headless)` | ينشئ جلسة Chrome. |
| `edge(headless)` | ينشئ جلسة Edge. |
| `get(url)` | ينتقل إلى URL. |
| `current_url()` | يرجع URL الصفحة الحالية. |
| `title()` | يرجع عنوان الصفحة الحالية. |
| `find_element(by)` | يرجع أول عنصر مطابق. |
| `find_elements(by)` | يرجع كل العناصر المطابقة. |
| `execute_script_strings(script)` | ينفذ JavaScript ويحول نتيجة `string[]` إلى `Vec<String>`. |
| `set_implicit_wait(timeout)` | يضبط مدة الانتظار الضمني. |
| `quit()` | ينهي جلسة المتصفح. |
| `active()` | يرجع ما إذا كانت الجلسة نشطة. |

## البحث عن برنامج التشغيل

ترتيب البحث: `ServiceOptions::driver_executable`، ثم متغيرات البيئة، ثم الأدلة ذات المسارات المطلقة في `PATH`.

المتغيرات: Firefox يستخدم `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`، وChrome يستخدم `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`، وEdge يستخدم `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`.
