
<div align="center">

<img width="100%" src="https://capsule-render.vercel.app/api?type=waving&color=0:050505,50:101827,100:00FF9C&height=210&section=header&text=OffScanner&fontSize=64&fontColor=00FF9C&animation=fadeIn&fontAlignY=38&desc=GAME%20MEMORY%20ANALYSIS%20TOOL&descAlignY=60&descSize=17" alt="OffScanner"/>

<br/>

<img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=500&size=16&duration=3000&pause=1000&color=00FF9C&center=true&vCenter=true&width=650&lines=Analyze+Memory.+Discover+Patterns.;Automated+Offset+Candidate+Detection;Built+for+Reverse+Engineering;Understand+What+Runs+Beneath." alt="Typing animation"/>

<br/><br/>

<img src="https://img.shields.io/badge/PLATFORM-WINDOWS-00FF9C?style=for-the-badge&logo=windows&logoColor=black"/>
<img src="https://img.shields.io/badge/ARCHITECTURE-x64-00FF9C?style=for-the-badge"/>
<img src="https://img.shields.io/badge/LANGUAGE-C%2B%2B-00FF9C?style=for-the-badge&logo=cplusplus&logoColor=black"/>
<img src="https://img.shields.io/badge/TYPE-MEMORY%20ANALYSIS-00FF9C?style=for-the-badge"/>

<br/><br/>

<a href="https://github.com/N90xByte/OffScanner">
<img src="https://img.shields.io/badge/GitHub-N90xByte-0D1117?style=for-the-badge&logo=github&logoColor=00FF9C"/>
</a>

</div>

---

# 🇮🇷 نسخه فارسی

## `01 // معرفی پروژه`

**OffScanner** یک ماژول تحلیل حافظه برای ویندوز است که با بررسی دوره‌ای مقادیر حافظه و رفتار آن‌ها، کاندیداهای احتمالی Offset را در پردازش بازی شناسایی می‌کند.

این پروژه از فرمت‌های ماژول `.dll` و `.asi` پشتیبانی می‌کند و نتایج شناسایی‌شده را در قالب یک فایل متنی قابل خواندن ذخیره می‌کند.

OffScanner می‌تواند به‌عنوان نقطهٔ شروعی برای موارد زیر استفاده شود:

- مهندسی معکوس و تحلیل حافظه
- بررسی ساختار داده‌های درون حافظه
- مشاهدهٔ تغییرات مقادیر در زمان اجرا
- تحقیق دربارهٔ Memory Layout
- توسعهٔ ابزارهای تحلیل برای محیط‌های آفلاین و مجاز

> **Core Philosophy:** فقط مقدار را بررسی نکن؛ ساختار پشت آن را درک کن.

## `02 // قابلیت‌ها`

| قابلیت | توضیحات |
|:---|:---|
| 🔍 Automated Scanning | جست‌وجوی خودکار کاندیداهای احتمالی حافظه |
| 🧠 Behavioral Analysis | بررسی تغییر مقادیر در چرخه‌های مختلف اسکن |
| 📊 Confidence Scoring | اختصاص امتیاز اطمینان تخمینی به کاندیداها |
| 📦 Multiple Outputs | پشتیبانی از خروجی DLL و ASI |
| 📝 Text Reports | ذخیرهٔ نتایج در فایل متنی |
| 🔗 CE Assistance | امکان استفاده از نتایج کمکی Cheat Engine |
| ⚡ Incremental Scanning | پشتیبانی از تنظیمات اسکن افزایشی |
| 🎯 Multiple Categories | بررسی دسته‌های مختلف مقادیر حافظه |

## `03 // پیش‌نیازها`

### محیط موردنیاز

- Windows 10 یا Windows 11
- سیستم‌عامل 64 بیتی
- پردازش هدف با معماری x64
- محیط C++ و وابستگی‌های موردنیاز پروژه

### ابزارهای تحلیل اختیاری

- Cheat Engine
- Process Hacker
- x64dbg
- ASI Loader سازگار

> [!IMPORTANT]
> از OffScanner فقط در نرم‌افزارها و محیط‌هایی استفاده کنید که مجوز بررسی آن‌ها را دارید. این پروژه برای دور زدن آنتی‌چیت یا مداخله در سرویس‌های آنلاین طراحی نشده است.

## `04 // فایل‌های خروجی`

پس از Build موفق، فایل‌های مستندشده در مسیر زیر قرار می‌گیرند:

```text
build/
└── Release/
    ├── OffScanner.dll
    └── OffScanner.asi
```

| فایل | توضیحات |
|:---|:---|
| `OffScanner.dll` | ماژول اصلی ویندوز |
| `OffScanner.asi` | نسخهٔ ماژول با پسوند ASI |
| `*_offsets.txt` | گزارش تولیدشده از نتایج اسکن |

هر دو فرمت DLL و ASI برای ارائهٔ عملکرد اصلی پروژه در نظر گرفته شده‌اند.

## `05 // راهنمای استفاده`

### روش اول: اجرای نسخه ASI

برای محیطی که از ASI Loader سازگار استفاده می‌کند:

1. فایل `OffScanner.asi` را در محل مناسب برای بارگذاری ماژول‌های ASI در محیط تست آفلاین قرار دهید.
2. از سازگاری نسخهٔ Loader و معماری x64 اطمینان حاصل کنید.
3. برنامهٔ هدف را اجرا کنید.
4. اجازه دهید برنامه در شرایط عادی اجرا شود تا داده‌های کافی برای مشاهدهٔ تغییرات جمع‌آوری شوند.
5. طبق مستندات پروژه، بازهٔ معمول مشاهدهٔ داده بین **۳۰ ثانیه تا ۱۰ دقیقه** است.
6. پس از تکمیل فرایند، پیام `All Founded` ممکن است نمایش داده شود.
7. فایل گزارش را در مسیر خروجی بررسی کنید.

مسیر خروجی:

```text
%LOCALAPPDATA%\<نام فایل اجرایی بدون پسوند>_offsets.txt
```

برای مثال:

```text
%LOCALAPPDATA%\game_offsets.txt
```

### روش دوم: بارگذاری DLL در محیط تست مجاز

نسخهٔ DLL برای محیط‌های تحلیل و تستی که بارگذاری ماژول در آن‌ها مجاز است در نظر گرفته شده است.

- از تطابق معماری ماژول و پردازش هدف اطمینان حاصل کنید.
- وابستگی‌های موردنیاز پروژه باید در دسترس باشند.
- وضعیت بارگذاری ماژول و تولید گزارش را از طریق ابزارهای مانیتورینگ بررسی کنید.
- پس از تکمیل تحلیل، فایل گزارش را از مسیر `%LOCALAPPDATA%` باز کنید.

### روش سوم: تحلیل کمکی با Cheat Engine

OffScanner امکان استفاده از خروجی کمکی Cheat Engine را نیز در نظر گرفته است.

مسیر فایل کمکی:

```text
%LOCALAPPDATA%\Temp\offscanner_ce_help.lua
```

مسیر فایل نتیجه:

```text
%LOCALAPPDATA%\Temp\offscanner_ce_result.txt
```

طبق مستندات پروژه:

- فایل کمکی توسط ماژول ایجاد می‌شود.
- نتایج تحلیل CE در فایل جداگانه ثبت می‌شوند.
- OffScanner فایل نتیجه را در بازه‌های **۲ ثانیه‌ای** بررسی می‌کند.
- کاندیداهای دریافتی می‌توانند با نتایج داخلی ابزار ادغام شوند.
- در صورت در دسترس نبودن Cheat Engine، اسکن داخلی ابزار به‌صورت مستقل ادامه پیدا می‌کند.

> استفاده از ابزارهای جانبی باید محدود به پردازش‌ها و محیط‌های مجاز باشد.

## `06 // دسته‌بندی‌های اسکن`

OffScanner کاندیداها را بر اساس رفتار مشاهده‌شده در حافظه دسته‌بندی می‌کند.

| Category | توضیحات |
|:---|:---|
| `health` | مقادیر شناور مرتبط با سلامتی |
| `stamina` | مقادیر مرتبط با استقامت |
| `ammo` | جفت مقادیر مرتبط با مهمات |
| `gold` | مقادیر صحیح مرتبط با منابع و پول |
| `decrease_int` | مقادیر صحیحی که کاهش پیدا می‌کنند |
| `increase_float` | مقادیر شناوری که افزایش پیدا می‌کنند |
| `position_vec3` | کاندیداهای مختصات سه‌بعدی |
| `view_matrix` | کاندیداهای ماتریس دوربین |
| `angle_pitch` | زاویهٔ عمودی دوربین |
| `angle_yaw` | زاویهٔ افقی دوربین |
| `no_reload` | کاندیداهای مرتبط با وضعیت Reload |
| `no_recoil` | کاندیداهای مرتبط با رفتار Recoil |
| `run_speed` | مقادیر سرعت حرکت |
| `game_speed` | مقادیر سرعت اجرای بازی |
| `god_mode` | کاندیداهای Boolean نزدیک داده‌های Health |
| `fly_mode` | کاندیداهای Boolean نزدیک داده‌های Position |
| `jump_height` | مقادیر شناور مرتبط با پرش |
| `invisible` | کاندیداهای مرتبط با وضعیت Visibility |
| `stealth` | مقادیر احتمالی مرتبط با Stealth |
| `no_fog` | کاندیداهای مرتبط با Fog |
| `no_grass` | کاندیداهای مرتبط با Grass |
| `enemy_esp` | کاندیداهای مرتبط با موقعیت Entityها |

> [!NOTE]
> نام دسته‌ها نشان‌دهندهٔ رفتار احتمالی کاندیداست، نه شناسایی قطعی متغیر واقعی بازی. دقت تشخیص به نوع برنامه و داده‌های مشاهده‌شده بستگی دارد.

## `07 // ساختار خروجی`

نمونهٔ ساختار گزارش:

```text
# OffScanner dump
# process: game.exe
# module base: 0x140000000
# cycles: 9
# elapsed: 47000 ms
# all_founded: true
# ce_available: false

health offset = 0x1A2B3C4 /96% (val=87.50)
ammo offset = 0x2B4C5D8 /95% (val=24)
gold offset = 0x3C5D6E8 /71% (val=1250)
position_vec3 offset = 0x6F8A9B0 /85%
view_matrix offset = 0x7A9BAC0 /80%
angle_pitch offset = 0x8BACBD0 /62%
angle_yaw offset = 0x9CBDCE0 /60%
```

### تفسیر فیلدها

| فیلد | معنی |
|:---|:---|
| `offset` | آفست کاندیدا نسبت به Base ماژول اصلی |
| `confidence` | امتیاز اطمینان تخمینی |
| `val` | آخرین مقدار مشاهده‌شده |
| `cycles` | تعداد چرخه‌های اسکن |
| `elapsed` | مدت زمان ثبت‌شده برای اسکن |
| `all_founded` | نشانگر تکمیل اسکن |
| `ce_available` | وضعیت دسترسی به قابلیت کمکی CE |

### نحوهٔ ثبت کاندیداها

طبق مستندات نسخهٔ اولیه:

- کاندیداهای با اطمینان کمتر از ۶۰٪ در فایل خروجی ثبت نمی‌شوند.
- اگر یک کاندیدا به‌تنهایی امتیاز ۹۵٪ یا بالاتر داشته باشد، همان کاندیدا ثبت می‌شود.
- در غیر این صورت، حداکثر سه کاندیدا می‌توانند در یک خط گزارش شوند.

> مقادیر مثال صرفاً برای نمایش ساختار گزارش هستند و Offset تأییدشدهٔ یک بازی مشخص محسوب نمی‌شوند.

## `08 // تخمین اطمینان تشخیص`

بازه‌های زیر مطابق مستندات اولیهٔ پروژه هستند و معیار Benchmark مستقل محسوب نمی‌شوند.

| Category | Confidence Estimate |
|:---|:---:|
| Health | 70–95% |
| Stamina | 60–75% |
| Ammo | 50–95% |
| Gold | 55–75% |
| Decrease Integer | 50–70% |
| Increase Float | 45–65% |
| Position | 70–90% |
| View Matrix | 75–90% |
| Camera Angles | 45–65% |
| No Reload | 55–70% |
| No Recoil | 40–55% |
| Run Speed | 50–65% |
| Game Speed | 40–55% |
| God Mode | 30–60% |
| Fly Mode | 30–55% |
| Jump Height | 35–55% |
| Invisible | 25–50% |
| Stealth | 45–60% |
| No Fog / No Grass | 25–45% |
| Enemy ESP | 40–60% |

> امتیاز Confidence اثبات نمی‌کند که کاندیدا دقیقاً همان متغیر موردنظر است. اعتبارسنجی مستقل همچنان ضروری است.

## `09 // بررسی و عیب‌یابی`

| مشکل | موارد قابل بررسی |
|:---|:---|
| فایل خروجی ساخته نمی‌شود | وضعیت اجرای ماژول و مجوز نوشتن در مسیر خروجی |
| گزارش خالی است | تکمیل شدن فرایند اسکن |
| Confidence پایین است | کافی بودن داده‌های مشاهده‌شده |
| عملکرد کند است | تنظیمات اسکن افزایشی |
| نتایج CE موجود نیست | در دسترس بودن ابزار و فایل کمکی |
| برنامه کرش می‌کند | سازگاری معماری و وابستگی‌ها |

### پارامترهای پیکربندی مستندشده

در راهنمای اولیه نام پارامترهای زیر ذکر شده است:

```cpp
kIncrementalScan
kScanIntervalMs
kMaxCandidatesPerCategory
```

مقادیر پیش‌فرض و محدودهٔ معتبر این گزینه‌ها باید از نسخهٔ فعلی سورس بررسی شوند؛ قبل از تغییر آن‌ها از نسخهٔ اصلی فایل‌های پیکربندی نسخهٔ پشتیبان تهیه کنید.

### فایل خروجی ایجاد نمی‌شود

- مسیر `%LOCALAPPDATA%` را بررسی کنید.
- از سازگاری معماری پردازش و ماژول مطمئن شوید.
- وضعیت اجرای ماژول را در محیط تست بررسی کنید.
- وجود خطاهای وابستگی یا دسترسی را بررسی کنید.

### عملکرد کند یا ناپایدار است

- وضعیت Incremental Scan را در پیکربندی بررسی کنید.
- مقادیر مربوط به فاصلهٔ زمانی اسکن را با توجه به عملکرد سیستم بررسی کنید.
- تعداد کاندیداهای نگهداری‌شده را در محدودهٔ مستندات پروژه تنظیم کنید.

### دقت نتایج پایین است

- داده‌های بیشتری از اجرای عادی برنامه جمع‌آوری کنید.
- مقادیر مشاهده‌شده را با رفتار واقعی برنامه مقایسه کنید.
- نتایج را با ابزارهای تحلیل مستقل اعتبارسنجی کنید.
- به امتیاز Confidence به‌عنوان نتیجهٔ قطعی تکیه نکنید.

## `10 // محدودیت‌ها`

- **عدم تشخیص نام واقعی آیتم‌ها:** ابزار دستهٔ رفتاری را گزارش می‌کند و الزاماً نام واقعی متغیر را نمی‌شناسد.
- **دقت اولیه:** نتیجهٔ چرخهٔ اول تضمین‌شده نیست.
- **مقادیر Boolean:** دسته‌هایی مانند God، Fly و Invisible ممکن است کاندیداهای اشتباه داشته باشند.
- **EnemyESP:** تشخیص این دسته دقیق نیست و طبق مستندات بر اساس فاصله انجام می‌شود، نه فهرست واقعی Entityها.
- **نمونه‌برداری دوره‌ای:** ابزار Hook واقعی روی حلقهٔ Update بازی ندارد و داده‌ها را در بازه‌های زمانی مشخص نمونه‌برداری می‌کند.
- **تغییر نسخه:** به‌روزرسانی برنامه یا بازی ممکن است باعث نامعتبر شدن نتایج قبلی شود.
- **محیط آنلاین:** برای دور زدن سیستم‌های آنتی‌چیت یا مداخله در سرویس‌های آنلاین طراحی نشده است.
- **جایگزین ابزارهای تحلیل نیست:** OffScanner جایگزین Cheat Engine، ReClass یا تحلیل دستی نمی‌شود.

## `11 // خلاصهٔ سریع`

1. نسخهٔ مناسب ماژول را برای محیط تست مجاز انتخاب کنید.
2. سازگاری معماری و وابستگی‌ها را بررسی کنید.
3. برنامهٔ هدف را در محیط آفلاین اجرا کنید.
4. اجازه دهید داده‌های کافی برای تحلیل جمع‌آوری شوند.
5. وضعیت تکمیل اسکن را بررسی کنید.
6. فایل `%LOCALAPPDATA%\<game>_offsets.txt` را باز کنید.
7. کاندیداها را به‌صورت مستقل اعتبارسنجی کنید.

## `12 // مشارکت در پروژه`

مشارکت و بازخوردهای فنی مورد استقبال هستند.

زمینه‌های پیشنهادی برای مشارکت:

- بهبود قابلیت اطمینان تشخیص
- بهینه‌سازی تحلیل حافظه
- بهبود مستندات
- بهینه‌سازی عملکرد
- تست سازگاری
- گزارش و رفع باگ

هنگام ثبت Issue، نسخهٔ سیستم‌عامل، معماری، شرایط بازتولید خطا و اطلاعات فنی غیرحساس را درج کنید.

---

# 🇬🇧 English Version

## `01 // OVERVIEW`

**OffScanner** is a Windows-based game memory analysis module designed to identify potential memory offset candidates through automated scanning and behavioral observation.

It supports `.dll` and `.asi` module formats and exports detected candidates into a readable text report.

The project can serve as a starting point for:

- Reverse engineering and memory analysis
- Understanding in-memory data structures
- Investigating changing runtime values
- Researching memory layouts
- Building analysis tools for authorized offline environments

> **Core Philosophy:** Don't just inspect the value. Understand the structure behind it.

## `02 // FEATURES`

| Feature | Description |
|:---|:---|
| 🔍 Automated Scanning | Searches for potential memory offset candidates |
| 🧠 Behavioral Analysis | Observes value changes over multiple scan cycles |
| 📊 Confidence Scoring | Assigns heuristic confidence scores to candidates |
| 📦 Multiple Outputs | Supports DLL and ASI module formats |
| 📝 Text Reports | Exports findings into readable text files |
| 🔗 CE Assistance | Optional Cheat Engine-assisted candidate analysis |
| ⚡ Incremental Scanning | Supports incremental scan configuration |
| 🎯 Multiple Categories | Analyzes several types of memory values |

## `03 // REQUIREMENTS`

### Environment

- Windows 10 / 11 (64-bit)
- 64-bit target process
- C++ build environment
- Required project dependencies

### Optional Analysis Tools

- Cheat Engine
- Process Hacker
- x64dbg
- Compatible ASI Loader

> [!IMPORTANT]
> Use OffScanner only with applications and environments you are authorized to inspect. This project is not intended to bypass anti-cheat protections or interfere with online services.

## `04 // OUTPUT FILES`

After a successful build, the documented output files are located in:

```text
build/
└── Release/
    ├── OffScanner.dll
    └── OffScanner.asi
```

| File | Description |
|:---|:---|
| `OffScanner.dll` | Main Windows module |
| `OffScanner.asi` | ASI-compatible module |
| `*_offsets.txt` | Generated scan report |

Both DLL and ASI formats are intended to provide the project's core functionality.

## `05 // USAGE GUIDE`

### Method 1: ASI Module

For environments using a compatible ASI Loader:

1. Place `OffScanner.asi` in the appropriate ASI module location within your authorized offline test environment.
2. Verify that the loader and target process use compatible x64 architectures.
3. Launch the target application.
4. Allow the application to run normally so the scanner can observe representative value changes.
5. According to the original project documentation, the usual observation period is between **30 seconds and 10 minutes**.
6. The `All Founded` message may appear when the process is complete.
7. Check the generated report.

Output location:

```text
%LOCALAPPDATA%\<executable name without extension>_offsets.txt
```

For example:

```text
%LOCALAPPDATA%\game_offsets.txt
```

### Method 2: DLL Module in an Authorized Test Environment

The DLL build is intended for analysis and test environments where module loading is permitted.

- Verify that the module architecture matches the target process.
- Ensure all required project dependencies are available.
- Monitor module status and report generation through your authorized analysis environment.
- Once analysis is complete, inspect the report under `%LOCALAPPDATA%`.

### Method 3: Cheat Engine Assistance

OffScanner also documents optional Cheat Engine-assisted analysis.

Helper file:

```text
%LOCALAPPDATA%\Temp\offscanner_ce_help.lua
```

Result file:

```text
%LOCALAPPDATA%\Temp\offscanner_ce_result.txt
```

According to the original project documentation:

- The module generates a helper file.
- CE analysis results are written to a separate text file.
- OffScanner checks the result file every **2 seconds**.
- External candidates may be merged with the scanner's internal results.
- If Cheat Engine is unavailable, the internal scanning process continues independently.

> External analysis tools should only be used with processes and environments you are authorized to inspect.

## `06 // SCAN CATEGORIES`

OffScanner categorizes candidates according to their observed memory behavior.

| Category | Description |
|:---|:---|
| `health` | Health-related floating-point values |
| `stamina` | Stamina-related values |
| `ammo` | Ammunition-related value pairs |
| `gold` | Currency-like integer values |
| `decrease_int` | Integer values that decrease |
| `increase_float` | Floating-point values that increase |
| `position_vec3` | Three-dimensional position candidates |
| `view_matrix` | Camera matrix candidates |
| `angle_pitch` | Vertical camera angle |
| `angle_yaw` | Horizontal camera angle |
| `no_reload` | Reload-related candidates |
| `no_recoil` | Recoil-related candidates |
| `run_speed` | Movement speed candidates |
| `game_speed` | Game timing candidates |
| `god_mode` | Boolean candidates near health data |
| `fly_mode` | Boolean candidates near position data |
| `jump_height` | Jump-related floating-point candidates |
| `invisible` | Visibility-related candidates |
| `stealth` | Stealth-related values |
| `no_fog` | Environment rendering candidates |
| `no_grass` | Environment rendering candidates |
| `enemy_esp` | Entity-position-related candidates |

> [!NOTE]
> Category names represent behavioral classifications, not guaranteed identification of the actual game variable. Candidate accuracy depends on the target application and observed behavior.

## `07 // OUTPUT FORMAT`

Example report structure:

```text
# OffScanner dump
# process: game.exe
# module base: 0x140000000
# cycles: 9
# elapsed: 47000 ms
# all_founded: true
# ce_available: false

health offset = 0x1A2B3C4 /96% (val=87.50)
ammo offset = 0x2B4C5D8 /95% (val=24)
gold offset = 0x3C5D6E8 /71% (val=1250)
position_vec3 offset = 0x6F8A9B0 /85%
view_matrix offset = 0x7A9BAC0 /80%
angle_pitch offset = 0x8BACBD0 /62%
angle_yaw offset = 0x9CBDCE0 /60%
```

### Understanding the Output

| Field | Meaning |
|:---|:---|
| `offset` | Candidate offset relative to the main module base |
| `confidence` | Heuristic candidate confidence score |
| `val` | Last observed value |
| `cycles` | Number of scan cycles |
| `elapsed` | Reported scan duration |
| `all_founded` | Scan completion indicator |
| `ce_available` | Cheat Engine assistance availability |

### Candidate Selection

According to the original project documentation:

- Candidates below 60% confidence are not written to the output file.
- If a single candidate reaches 95% confidence or higher, only that candidate is recorded.
- Otherwise, up to three candidates may be listed on the same line.

> The sample values are illustrative and are not verified offsets for a specific game.

## `08 // DETECTION & ACCURACY`

The following ranges are documented in the original project guide. They are heuristic estimates, not independently benchmarked accuracy measurements.

| Category | Confidence Estimate |
|:---|:---:|
| Health | 70–95% |
| Stamina | 60–75% |
| Ammo | 50–95% |
| Gold | 55–75% |
| Decrease Integer | 50–70% |
| Increase Float | 45–65% |
| Position | 70–90% |
| View Matrix | 75–90% |
| Camera Angles | 45–65% |
| No Reload | 55–70% |
| No Recoil | 40–55% |
| Run Speed | 50–65% |
| Game Speed | 40–55% |
| God Mode | 30–60% |
| Fly Mode | 30–55% |
| Jump Height | 35–55% |
| Invisible | 25–50% |
| Stealth | 45–60% |
| No Fog / No Grass | 25–45% |
| Enemy ESP | 40–60% |

> A confidence score does not prove that a candidate represents the intended variable. Independent validation is still required.

## `09 // TROUBLESHOOTING`

| Problem | Suggested Check |
|:---|:---|
| No output file | Check module status and output write permissions |
| Empty report | Verify that scanning completed |
| Low confidence | Collect more representative observations |
| Slow performance | Review incremental scan settings |
| Missing CE results | Verify CE availability and helper file status |
| Application crash | Check architecture compatibility and dependencies |

### Documented Configuration Parameters

The original guide references the following configuration names:

```cpp
kIncrementalScan
kScanIntervalMs
kMaxCandidatesPerCategory
```

Their actual defaults and supported ranges should be confirmed against the current source code. Back up the original configuration files before making changes.

### Output File Is Not Created

- Check that `%LOCALAPPDATA%` is accessible.
- Verify that the module and target process use compatible architectures.
- Check module status in the authorized test environment.
- Review dependency and permission errors.

### Slow or Unstable Performance

- Review the Incremental Scan configuration.
- Review scan interval settings in relation to system performance.
- Keep the number of retained candidates within the documented project limits.

### Low Detection Confidence

- Collect more representative runtime observations.
- Compare detected values with actual application behavior.
- Validate candidates using independent analysis tools.
- Do not treat confidence scores as definitive results.

## `10 // LIMITATIONS`

- **No item-name identification:** The scanner reports behavioral categories, not necessarily the actual variable name.
- **Initial accuracy:** First-cycle results are not guaranteed to be accurate.
- **Boolean values:** Categories such as God, Fly, and Invisible may contain false positives.
- **EnemyESP:** Detection is not precise and is documented as distance-based rather than based on an actual entity list.
- **Periodic sampling:** The tool does not install a real hook into the game's update loop. It samples values periodically.
- **Version changes:** Application or game updates may invalidate previously identified candidates.
- **Online environments:** The project is not intended to bypass anti-cheat systems or interfere with online services.
- **Not a replacement for analysis tools:** OffScanner does not replace Cheat Engine, ReClass, or manual reverse engineering.

## `11 // QUICK START`

1. Choose the appropriate module format for your authorized test environment.
2. Verify architecture compatibility and dependencies.
3. Launch the target application in an offline environment.
4. Allow enough runtime observations to be collected.
5. Check the scan completion status.
6. Open `%LOCALAPPDATA%\<game>_offsets.txt`.
7. Independently validate the relevant candidates.

## `12 // CONTRIBUTING`

Contributions and technical feedback are welcome.

Suggested contribution areas:

- Detection reliability
- Memory analysis improvements
- Documentation
- Performance optimization
- Compatibility testing
- Bug reports

When reporting an issue, include the operating system version, architecture, reproducible conditions, and relevant non-sensitive technical details.

---

## `13 // PROJECT IDENTITY`

<div align="center">

<img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=600&size=18&duration=2500&pause=900&color=00FF9C&center=true&vCenter=true&width=500&lines=ANALYZE.;UNDERSTAND.;DISCOVER.;REBUILD." alt="Project identity"/>

<br/><br/>

**N90xByte — Reverse Engineering & Software Analysis**

<sub>Built to explore software internals.</sub>

<br/><br/>

<a href="https://github.com/N90xByte/OffScanner">
<img src="https://img.shields.io/badge/EXPLORE%20SOURCE-00FF9C?style=for-the-badge&logo=github&logoColor=black"/>
</a>

<br/><br/>

<img width="100%" src="https://capsule-render.vercel.app/api?type=waving&color=0:00FF9C,50:101827,100:050505&height=120&section=footer"/>

</div>
