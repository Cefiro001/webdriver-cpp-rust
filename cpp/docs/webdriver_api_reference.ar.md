# مرجع واجهة cppwebdriver البرمجية

اللغات: العربية | [中文](webdriver_api_reference.zh.md) | [English](webdriver_api_reference.md) | [Français](webdriver_api_reference.fr.md) | [Русский](webdriver_api_reference.ru.md) | [Español](webdriver_api_reference.es.md) | [日本語](webdriver_api_reference.ja.md)

الترويسة:

```cpp
#include "cppwebdriver/webdriver.hpp"
```

مساحة الأسماء:

```cpp
namespace cppwebdriver
```

يسرد هذا المستند الواجهة العامة المتاحة بعد تضمين `webdriver.hpp`.

## بداية سريعة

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

نوع المتصفح المستخدم في جلسة WebDriver.

| القيمة | الوصف |
| --- | --- |
| `Firefox` | يستخدم Firefox مع geckodriver. |
| `Chrome` | يستخدم Google Chrome مع chromedriver. |
| `Edge` | يستخدم Microsoft Edge مع msedgedriver. |

## enum LocatorStrategy

استراتيجية البحث عن العناصر: `Id`, `Name`, `CssSelector`, `XPath`, `LinkText`, `PartialLinkText`, `TagName`. غالبا يفضل استخدام دوال الإنشاء في `By`.

## دوال تحويل المتصفح

```cpp
std::string to_string(Browser browser);
Browser browser_from_string(std::string_view value);
```

- `to_string` ترجع اسم capabilities الخاص بـ WebDriver.
- `browser_from_string` تقبل `firefox`, `ff`, `chrome`, `google-chrome`, `edge`, `msedge`, `microsoftedge`.
- الاسم غير المدعوم يؤدي إلى رمي `std::invalid_argument`.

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

شرط البحث الذي يمرر إلى `find_element` و`find_elements`.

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
| `browser_binary` | فارغ | مسار صريح لملف المتصفح التنفيذي. |
| `arguments` | فارغ | وسائط تشغيل إضافية للمتصفح. |

## struct ServiceOptions

| الحقل | الافتراضي | الوصف |
| --- | --- | --- |
| `auto_start` | `true` | يشغل خدمة WebDriver تلقائيا. |
| `driver_executable` | فارغ | مسار صريح لملف برنامج التشغيل. |
| `port` | `0` | عند `0` يتم اختيار منفذ حر تلقائيا. |
| `log_path` | فارغ | وجهة سجلات stdout/stderr للخدمة. |
| `arguments` | فارغ | وسائط إضافية تمرر إلى خدمة برنامج التشغيل. |
| `startup_timeout` | `15 ثانية` | أقصى مدة انتظار لبدء الخدمة. |

إذا كان `auto_start` يساوي `false`، فاضبط `port` على منفذ خدمة WebDriver تعمل مسبقا.

## struct DebugOptions

| الحقل | الافتراضي | الوصف |
| --- | --- | --- |
| `enabled` | `false` | تفعيل سجلات التصحيح. |
| `dump_http` | `false` | يسجل طريقة HTTP ورمز الحالة وأحجام أجسام الرسائل فقط. |
| `keep_driver_alive` | `false` | عدم إنهاء عملية برنامج التشغيل بالقوة عند الإغلاق. |
| `log_path` | فارغ | مسار سجل HTTP. عند الفراغ يستخدم `webdriver-http.log`. |

## struct WebDriverConfig

الإعداد العام الذي يحتوي على `browser` و`service` و`debug` و`http_timeout`.

## class WebDriverError

استثناء يرمى عند إرجاع WebDriver HTTP API خطأ أو فشل طلب مرتبط.

| العضو | الوصف |
| --- | --- |
| `http_status()` | رمز حالة HTTP. |
| `method()` | طريقة HTTP التي فشلت. |
| `path()` | مسار WebDriver API الذي فشل. |
| `response_body()` | نص الاستجابة الخام من خدمة WebDriver. |

## class WebElement

يمثل عنصر DOM واحدا يرجعه `find_element` أو `find_elements`.

| العضو | الوصف |
| --- | --- |
| `id()` | يرجع معرف عنصر WebDriver الداخلي. |
| `text()` | يرجع النص المرئي كسلسلة UTF-8. |
| `attribute(name)` | يرجع قيمة خاصية. |
| `click()` | ينقر على العنصر. |
| `clear()` | يمسح عنصر إدخال. |
| `send_keys(text)` | يرسل نص UTF-8 إلى عنصر إدخال. |

استدعاء العمليات على `WebElement` فارغ منشأ افتراضيا يرمي `std::logic_error`.

## class WebDriver

يدير جلسة المتصفح. يمكن نقل `WebDriver` ولا يمكن نسخه.

| العضو | الوصف |
| --- | --- |
| `WebDriver(config)` | يشغل الخدمة حسب الإعداد وينشئ جلسة متصفح. |
| `firefox(headless)` | ينشئ جلسة Firefox. |
| `chrome(headless)` | ينشئ جلسة Chrome. |
| `edge(headless)` | ينشئ جلسة Edge. |
| `get(url)` | ينتقل إلى URL. |
| `current_url()` | يرجع URL الصفحة الحالية. |
| `title()` | يرجع عنوان الصفحة الحالية. |
| `find_element(by)` | يرجع أول عنصر مطابق. |
| `find_elements(by)` | يرجع كل العناصر المطابقة. |
| `execute_script_strings(script)` | ينفذ JavaScript ويحول نتيجة `string[]` إلى `std::vector<std::string>`. |
| `set_implicit_wait(timeout)` | يضبط مدة الانتظار الضمني. |
| `quit()` | ينهي جلسة المتصفح، ويمكن استدعاؤه أكثر من مرة. |
| `active()` | يرجع ما إذا كانت الجلسة نشطة. |

## البحث عن برنامج التشغيل

ترتيب البحث: `ServiceOptions::driver_executable`، ثم متغيرات البيئة، ثم الأدلة ذات المسارات المطلقة في `PATH`.

المتغيرات: Firefox يستخدم `GECKODRIVER` / `WEBDRIVER_FIREFOX_DRIVER`، وChrome يستخدم `CHROMEDRIVER` / `WEBDRIVER_CHROME_DRIVER`، وEdge يستخدم `MSEDGEDRIVER` / `WEBDRIVER_EDGE_DRIVER`.
