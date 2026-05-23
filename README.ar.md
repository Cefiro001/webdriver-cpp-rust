# عملاء WebDriver للغتي C++ وRust

اللغات: العربية | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | [日本語](README.ja.md)

يحتوي هذا المستودع على عملاء WebDriver صغيرين وخفيفي الاعتماديات للغتي C++ وRust.

يتصل العميلان مباشرة بواجهة W3C WebDriver HTTP API، ويمكنهما تشغيل عملية WebDriver تلقائيا. Firefox هو المتصفح الافتراضي، مع إبقاء دعم Chrome وEdge متاحا في الواجهة البرمجية.

## البنية

- `cpp/`: مكتبة WebDriver للغة C++23
- `rust/`: مكتبة WebDriver للغة Rust 2024 edition

## الميزات

- تشغيل تلقائي لـ `geckodriver` أو `chromedriver` أو `msedgedriver`
- دعم Firefox وChrome وEdge
- البحث عن العناصر، وقراءة النصوص والسمات، والنقر، والمسح، وإرسال المفاتيح، والانتظار الضمني، وتنفيذ JavaScript مع إرجاع مصفوفات نصية
- يعمل على Windows وLinux
- فحوصات حجم وحدود لاستجابات HTTP
- سجلات تصحيح لخدمة WebDriver وحركة HTTP

## البحث عن برنامج التشغيل

يتم البحث عن ملف برنامج التشغيل بالترتيب التالي:

1. المسار المحدد صراحة في الإعدادات
2. متغيرات البيئة
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. دليل العمل الحالي
4. `./drivers`
5. `PATH`

في Windows تستخدم أسماء الملفات اللاحقة `.exe`. في Linux لا تستخدم هذه اللاحقة.

## البناء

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

راجع ملف README في كل دليل فرعي للتفاصيل.

- [README الخاص بـ C++](cpp/README.ar.md)
- [README الخاص بـ Rust](rust/README.ar.md)
