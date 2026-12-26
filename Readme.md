
<div align="center">

<img width="100%" src="https://capsule-render.vercel.app/api?type=waving&color=0:050505,50:101827,100:00FF9C&height=210&section=header&text=OffScanner&fontSize=64&fontColor=00FF9C&animation=fadeIn&fontAlignY=38&desc=GAME%20MEMORY%20ANALYSIS%20TOOL&descAlignY=60&descSize=17" alt="OffScanner"/>

<br/>

<img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=500&size=16&duration=3000&pause=1000&color=00FF9C&center=true&vCenter=true&width=650&lines=Analyze+Memory.+Discover+Patterns.;Automated+Offset+Candidate+Detection;Built+for+Reverse+Engineering;Understand+What+Runs+Beneath." alt="Typing animation"/>

<br/><br/>

<img src="https://img.shields.io/badge/PLATFORM-WINDOWS-00FF9C?style=for-the-badge&logo=windows&logoColor=black"/>
<img src="https://img.shields.io/badge/ARCHITECTURE-x64-00FF9C?style=for-the-badge"/>
<img src="https://img.shields.io/badge/LANGUAGE-C%2B%2B20-00FF9C?style=for-the-badge&logo=cplusplus&logoColor=black"/>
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
| ⚡ Incremental Scanning | اسکن افزایشی روی مناطق داغ حافظه |
| 🎯 Multiple Categories | بررسی دسته‌های مختلف مقادیر حافظه |
| 🧬 Pointer Chain Scoring | یافتن زنجیرهٔ Pointer تا ۵ Hop و امتیازدهی به کاندیداها |
| 🛡️ VEH Trap Detection | شناسایی صفحات تله (Guard Page) و کاهش امتیاز کاندیداهای تله |
| 🎚️ Calibration | محدودسازی بازهٔ مقادیر بر اساس مشاهده‌های واقعی اجرا |
| 🔥 Hot Value Tracking | پایش سریع کاندیداهای برتر در یک Thread جداگانه |

## `03 // پیش‌نیازها`

### محیط Build

- Windows 10 یا Windows 11 — سیستم‌عامل 64 بیتی
- **Visual Studio 2019/2022/2026 Build Tools** با workload «Desktop development with C++» (کامپایلر MSVC v14x)
- **CMake 3.20 یا بالاتر**
- پردازش هدف با معماری x64

### ابزارهای تحلیل اختیاری

- Cheat Engine
- Process Hacker
- x64dbg
- ASI Loader سازگار

> [!IMPORTANT]
> از OffScanner فقط در نرم‌افزارها و محیط‌هایی استفاده کنید که مجوز بررسی آن‌ها را دارید. این پروژه برای دور زدن آنتی‌چیت یا مداخله در سرویس‌های آنلاین طراحی نشده است.

## `04 // ساخت پروژه از سورس`

### روش اول: CMake

```bat
git clone https://github.com/N90xByte/OffScanner.git
cd OffScanner
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

> [!NOTE]
> با VS 2026 از `-G "Visual Studio 18 2026"` استفاده کنید. نام ژنراتور باید با نسخهٔ VS نصب‌شده هم‌خوان باشد.

### روش دوم: Visual Studio IDE

1. پوشهٔ پروژه را با **Open Folder → CMake** باز کنید.
2. Configuration را روی `Release` و Platform را روی `x64` بگذارید.
3. از منوی `Build → Build All` استفاده کنید.

### خروجی‌های Build

پس از Build موفق، فایل‌ها در مسیر زیر قرار می‌گیرند:

```text
build/Release/
├── OffScanner.dll      (~208 KB، x64)
├── OffScanner.asi      (کپی خودکار DLL با پسوند ASI)
├── OffScanner.lib
└── OffScanner.exp
```

بیلد با `/W4 /WX` (Warnings-as-Errors)، `/GS` و `/guard:cf` پیکربندی شده است؛ یعنی هر Warning یک خطا محسوب می‌شود.

### Export های DLL

| Export | عملکرد |
|:---|:---|
| `Initialize` | مقداردهی اولیه (TRUE برمی‌گرداند) |
| `Shutdown` | توقف و آزادسازی کامل Scanner |
| `GetStatus` | برگرداندن شمارهٔ چرخهٔ جاری اسکن (۰ = غیرفعال) |

## `05 // معماری کد`

```text
src/
├── dllmain.cpp        نقطهٔ ورود ماژول، Thread اصلی، پیام All Founded
├── scanner.cpp/.h     موتور اصلی اسکن: یک پاس نمونه‌برداری در هر چرخه + تاریخچهٔ چند-چرخه‌ای
├── scan_core.h        Cell: تاریخچهٔ نمونه‌های یک word چهار‌بایتی (حلقهٔ ۱۲تایی)، تفکیک int/float از bit-pattern
├── scan_classify.h    طبقه‌بند قاعده‌محور برای هر سلول + پاس ساختاری (runهای vec3، pitch بعد از بردار)
├── patterns.h         ثابت‌های پیکربندی، بازه‌های مقادیر، enum دسته‌ها
├── memory.cpp/.h      لایهٔ دسترسی حافظه (RPM، regionها، exports، sections)
├── veh_trap.cpp/.h    تله‌گذاری Guard Page + VEH برای شناسایی صفحات درگیر موتور بازی
├── calibration.cpp/.h بازهٔ واقعی مقادیر مشاهده‌شده به‌ازای هر دسته
├── hot_tracker.cpp/.h پایش سریع کاندیداهای برتر (Thread مستقل، ۱۰۰ms)
├── ce_engine.cpp/.h   همکاری با Cheat Engine از طریق فایل‌های Temp
└── output.cpp/.h      تولید گزارش متنی با Write اتمی (MoveFileExW)
```

### چرخهٔ اسکن (Scan Cycle)

هر چرخه شامل مراحل زیر است:

1. **Refresh heap map** — `VehTrap::RefreshHeapRanges()` هیپ‌های پروسه را پیمایش می‌کند؛ آن صفحه‌ها هرگز نمونه‌برداری و هرگز guard نمی‌شوند
2. **Sample** — یک خواندن از تمام Regionهای private متعهدشده؛ stack (region بعد از صفحهٔ `PAGE_GUARD`) و chunkهای heap رد می‌شوند؛ هر word چهار‌بایتی در بازهٔ یک دسته یک `Cell` می‌شود و یک نمونه می‌گیرد
3. **Classify پاس ۱** — هر سلول با تاریخچهٔ کافی بر اساس ۱۲ نمونهٔ خودش (ثابت ماندن بین ضربه‌ها، تغییر در هر نمونه، intی که فقط زیاد می‌شود…) و twinهای ±۴ بایت خود قضاوت می‌شود
4. **Classify پاس ۲ (ساختاری)** — hitها بر اساس آدرس مرتب می‌شوند؛ run سه‌تایی از floatهای متغیر مجاور یک vec3 است، float متغیر در بازهٔ ±۹۰ بلافاصله بعد از آن pitch است، هر float متغیر دیگر تنزل می‌یابد؛ سپس هر hit به‌ازای هر فیلد هستهٔ دیگر در ±0x40 می‌گیرد +5 (حداکثر ۴) و وقتی حداکثر یک همسایه دارد −15
5. **Rank** — به‌ازای هر دسته بر اساس اطمینان، سپس تعداد همسایه‌های ساختاری، سپس تعداد نمونه، سپس آدرس
6. **Stop check** — وقتی هر سلول تاریخچهٔ کامل دارد (`kMinScanCycles`)، اسکن وقتی پایان می‌یابد که برندگان health/ammo/position ≥۸۰٪ باشند و برای `kStableCyclesToStop` چرخه آدرس یکسان بمانند (`all_founded: true`)

### سیستم امتیاز اطمینان

- هر قاعده امتیاز پایه می‌دهد: health با twin ثابت ۹۵، بدون twin ۷۰؛ stamina ۹۰/۷۰؛ ammo ۹۵/۷۵؛ gold ۹۰/۷۵؛ vec3 ۸۵؛ yaw ۸۵؛ pitch ۸۵ (۷۰ وقتی بردار جای دیگری است)؛ تنظیم سرعت ثابت ۴۵
- پاس ساختاری: +۵ به‌ازای هر فیلد هستهٔ دیگر در ±0x40 (حداکثر ۴)، −۱۵ برای hit با حداکثر یک همسایه؛ جمع سقف ۹۹ دارد
- float ثابت در **تمام** بازه‌های سرعتی که جا می‌شود ثبت می‌شود (1.0 هم run speed است، هم game speed، هم jump height)؛ مقدار به‌تنهایی نمی‌تواند یکی را انتخاب کند
- VEH-trapped pages −30%، guard pages −40%
- تأیید CE تا +۲۵٪ (`kCEConfidenceBonus`)
- فقط کاندیداها ≥ `kMinConfidenceWrite` (۶۰) نوشته می‌شوند

## `06 // پیکربندی`

تمام پارامترها در `src/patterns.h` تعریف شده‌اند و پیش از Build قابل تغییرند:

| ثابت | مقدار پیش‌فرض | توضیحات |
|:---|:---:|:---|
| `kIncrementalScan` | `true` | پس از چرخهٔ اول، فقط مناطق داغ + ۲۵٪ تصادفی اسکن می‌شوند |
| `kScanIntervalMs` | `5000` | فاصلهٔ بین چرخه‌های اسکن |
| `kMaxCandidatesPerCategory` | `96` | حداکثر کاندیدای نگهداری‌شده در هر دسته |
| `kMinScanCycles` | `6` | حداقل چرخه قبل از امکان توقف |
| `kMaxScanCycles` | `60` | توقف اجباری پس از این چرخه‌ها |
| `kStableCyclesToStop` | `3` | تعداد چرخهٔ پایدار برای توقف (`allFounded`) |
| `kScanThreads` | `4` | تعداد Thread موازی اسکن |
| `kReadChunk` | `0x10000` | سایز هر chunk خواندن حافظه |
| `kMaxRegionScanBytes` | `0x80000` | حداکثر بایت اسکن‌شده از هر Region |
| `kMaxHotRegions` | `32` | حداکثر مناطق داغ نگهداری‌شده |
| `kMaxPointerHops` | `5` | عمق زنجیرهٔ Pointer |
| `kPointerMaxOffset` | `0x2000` | حداکثر فاصلهٔ Pointer تا هدف |
| `kMaxBFSNodes` | `100000` | سقف گره‌های BFS جست‌وجوی زنجیره |
| `kMinConfidenceWrite` | `60` | حداقل امتیاز برای درج در گزارش |
| `kSingleWinnerConf` | `95` | امتیاز تک‌کاندیدا در خط |
| `kCalibrationCycles` | `3` | چرخهٔ شروع کالیبراسیون |
| `kHotTrackerMs` | `100` | فاصلهٔ پایش سریع کاندیداهای برتر |
| `kHotTrackerMinConf` | `70` | حداقل امتیاز برای ورود به Hot Tracker |
| `kPointerChainMinConf` | `60` | حداقل امتیاز برای بررسی زنجیره |
| `kCEPollMs` | `2000` | فاصلهٔ بررسی فایل نتیجهٔ CE |
| `kCEConfidenceBonus` | `25` | پاداش تأیید CE |
| `kTrapIPThreshold` | `5` | حداقل IPهای متمایز روی یک صفحه برای برچسب تله |
| `kTrapWatchMs` | `400` | مدت پایش صفحهٔ تله |
| `kEntityPairMinDist` | `0x100` | حداقل فاصلهٔ جفت Entity (Enemy ESP) |
| `kEntityPairMaxDist` | `0x10000` | حداکثر فاصلهٔ جفت Entity |

### بازه‌های مقادیر (Heuristic)

| بازه | محدوده |
|:---|:---|
| `kHealthRange` | 1.0 تا 2000.0 (float) |
| `kStaminaRange` | 1.0 تا 500.0 |
| `kRunSpeedRange` | 1.0 تا 20.0 |
| `kAnglePitch` | −90 تا +90 |
| `kAngleYaw` | −360 تا +360 |
| `kJumpRange` | 1.0 تا 100.0 |
| `kStealthRange` | 0.0 تا 1.0 |
| `kRecoilRange` | 0.0 تا 5.0 |
| `kAmmoRange` | 0 تا 9999 (int) |
| `kGoldRange` | 0 تا 1,000,000,000 (int) |

> قبل از تغییر ثابت‌ها، از `patterns.h` نسخهٔ پشتیبان تهیه کنید. بازه‌های خیلی باز، نرخ False Positive را بالا می‌برند.

## `07 // فایل‌های خروجی`

### گزارش اصلی

مسیر: `%LOCALAPPDATA%\<نام پردازش بدون پسوند>_offsets.txt`

### فایل‌های کمکی Cheat Engine

```text
%LOCALAPPDATA%\Temp\offscanner_ce_help.lua     (اسکریپت تولیدشده)
%LOCALAPPDATA%\Temp\offscanner_ce_result.txt   (نتیجهٔ تحلیل CE)
```

## `08 // راهنمای استفاده`

### روش اول: اجرای نسخه ASI

برای محیطی که از ASI Loader سازگار استفاده می‌کند:

1. فایل `OffScanner.asi` را در محل مناسب برای بارگذاری ماژول‌های ASI در محیط تست آفلاین قرار دهید.
2. از سازگاری نسخهٔ Loader و معماری x64 اطمینان حاصل کنید.
3. برنامهٔ هدف را اجرا کنید.
4. اجازه دهید برنامه در شرایط عادی اجرا شود تا داده‌های کافی برای مشاهدهٔ تغییرات جمع‌آوری شوند.
5. بازهٔ معمول مشاهدهٔ داده بین **۳۰ ثانیه تا ۱۰ دقیقه** است.
6. پس از تکمیل فرایند، پیام `All Founded` نمایش داده می‌شود.
7. فایل گزارش را در مسیر خروجی بررسی کنید.

### روش دوم: بارگذاری DLL در محیط تست مجاز

نسخهٔ DLL برای محیط‌های تحلیل و تستی که بارگذاری ماژول در آن‌ها مجاز است در نظر گرفته شده است.

- از تطابق معماری ماژول و پردازش هدف اطمینان حاصل کنید.
- وضعیت بارگذاری ماژول و تولید گزارش را از طریق ابزارهای مانیتورینگ بررسی کنید.
- برای توقف، `Shutdown` را از یک Loader خارجی فراخوانی کنید.
- پس از تکمیل تحلیل، فایل گزارش را از مسیر `%LOCALAPPDATA%` باز کنید.

### روش سوم: تحلیل کمکی با Cheat Engine

OffScanner امکان استفاده از خروجی کمکی Cheat Engine را نیز در نظر گرفته است:

- فایل کمکی توسط ماژول در چرخهٔ دوم ایجاد می‌شود (فقط در صورت اجرای CE).
- اسکریپت `offscanner_ce_help.lua` را در CE از مسیر `Table → Run Script` اجرا کنید.
- نتایج تحلیل CE در `offscanner_ce_result.txt` ثبت می‌شوند.
- OffScanner فایل نتیجه را هر **۲ ثانیه** بررسی می‌کند و کاندیداهای دریافتی را ادغام می‌کند.
- در صورت در دسترس نبودن Cheat Engine، اسکن داخلی ابزار به‌صورت مستقل ادامه پیدا می‌کند.

> استفاده از ابزارهای جانبی باید محدود به پردازش‌ها و محیط‌های مجاز باشد.

## `09 // دسته‌بندی‌های اسکن`

OffScanner کاندیداها را بر اساس رفتار مشاهده‌شده در حافظه دسته‌بندی می‌کند.

| Category | توضیحات | روش تشخیص |
|:---|:---|:---|
| `health` | مقادیر شناور مرتبط با سلامتی | کاهش float در بازهٔ 1–2000 |
| `stamina` | مقادیر مرتبط با استقامت | کاهش float سریع |
| `ammo` | جفت مقادیر مرتبط با مهمات | الگوی int جفتی `cur<=max` |
| `gold` | مقادیر صحیح مرتبط با منابع | افزایش int |
| `decrease_int` | مقادیر صحیح کاهشی | مشاهدهٔ کاهش |
| `increase_float` | مقادیر شناور افزایشی | مشاهدهٔ افزایش |
| `position_vec3` | کاندیداهای مختصات سه‌بعدی | تغییر ۲ یا ۳ محور vec3 |
| `view_matrix` | کاندیدای ماتریس دوربین | الگوی Orthonormal 4x4 + Det≈1 |
| `angle_pitch` | زاویهٔ عمودی دوربین | تغییر float در بازهٔ ±90 |
| `angle_yaw` | زاویهٔ افقی دوربین | تغییر float در بازهٔ ±360 |
| `no_reload` | کاندیداهای Reload | مقدار ≥1 با همسایهٔ صفر |
| `no_recoil` | کاندیداهای Recoil | نوسان float کوچک |
| `run_speed` | مقادیر سرعت حرکت | تغییر float در بازهٔ 1–20 |
| `game_speed` | مقادیر سرعت بازی | float نزدیک 1.0 |
| `god_mode` | Boolean نزدیک Health | bool در ±16 بایت از Health |
| `fly_mode` | Boolean نزدیک Position | bool در ±64 بایت از Position |
| `jump_height` | مقادیر مرتبط با پرش | float نزدیک Position |
| `invisible` | کاندیداهای Visibility | bool دورتر از Health |
| `stealth` | مقادیر Stealth | تغییر float در بازهٔ 0–1 |
| `no_fog` | کاندیداهای Fog | bool نزدیک ViewMatrix |
| `no_grass` | کاندیداهای Grass | bool دورتر از ViewMatrix |
| `enemy_esp` | موقعیت Entityها | جفت Position با Stride منطقی |

> [!NOTE]
> نام دسته‌ها نشان‌دهندهٔ رفتار احتمالی کاندیداست، نه شناسایی قطعی متغیر واقعی بازی. دقت تشخیص به نوع برنامه و داده‌های مشاهده‌شده بستگی دارد.

## `10 // ساختار خروجی`

نمونهٔ ساختار گزارش:

```text
# OffScanner dump
# process: game.exe
# module base: 0x140000000
# cycles: 9
# elapsed: 47000 ms
# all_founded: true
# ce_available: false

health offset = 0x1A2B3C4 /96% (val=87.50)  # decreased
ammo offset = 0x2B4C5D8 /95% (val=24)  # int pair (cur<=max)
gold offset = 0x3C5D6E8 /71% (val=1250)
position_vec3 offset = 0x6F8A9B0 /85% (val=-104.23)
view_matrix offset = 0x7A9BAC0 /80%
angle_pitch offset = 0x8BACBD0 /62% (val=-32.40)
angle_yaw offset = 0x9CBDCE0 /60% (val=152.75)
```

### تفسیر فیلدها

| فیلد | معنی |
|:---|:---|
| `offset` | آفست کاندیدا نسبت به Base ماژول اصلی — کاندیداهای Heap با پسوند `# heap-abs` به‌صورت آدرس مطلق گزارش می‌شوند |
| `confidence` | امتیاز اطمینان تخمینی |
| `val` | آخرین مقدار مشاهده‌شده |
| `# note` | دلیل انتخاب (کاهش، افزایش، الگو، زنجیره، تله، رفتار تاریخچه‌ای و…) |
| `cycles` | تعداد چرخه‌های اسکن |
| `elapsed` | مدت زمان ثبت‌شده برای اسکن |
| `all_founded` | نشانگر تکمیل اسکن |
| `ce_available` | وضعیت دسترسی به قابلیت کمکی CE |

### نحوهٔ ثبت کاندیداها

- کاندیداهای با اطمینان کمتر از **۶۰٪** در فایل خروجی ثبت نمی‌شوند.
- اگر یک کاندیدا به‌تنهایی امتیاز **۹۵٪** یا بالاتر داشته باشد، همان کاندیدا ثبت می‌شود (و Runner-up بالای ۸۰٪ به‌صورت Comment درج می‌گردد).
- در غیر این صورت، حداکثر سه کاندیدا در یک خط گزارش می‌شوند.
- نوشتن فایل **اتمی** است (tmp + `MoveFileExW`) و گزارش ناقص روی دیسک نمی‌ماند.

> مقادیر مثال صرفاً برای نمایش ساختار گزارش هستند و Offset تأییدشدهٔ یک بازی مشخص محسوب نمی‌شوند.

## `11 // تخمین اطمینان تشخیص`

بازه‌های زیر مطابق مستندات پروژه هستند و معیار Benchmark مستقل محسوب نمی‌شوند.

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

## `12 // بررسی و عیب‌یابی`

| مشکل | موارد قابل بررسی |
|:---|:---|
| فایل خروجی ساخته نمی‌شود | وضعیت اجرای ماژول و مجوز نوشتن در `%LOCALAPPDATA%` |
| گزارش خالی است | تکمیل شدن فرایند اسکن (حداقل ۶ چرخه) |
| Confidence پایین است | کافی بودن داده‌های مشاهده‌شده |
| عملکرد کند است | غیرفعال‌سازی `kIncrementalScan` یا افزایش `kScanIntervalMs` |
| نتایج CE موجود نیست | در دسترس بودن CE و اجرای اسکریپت Lua |
| برنامه کرش می‌کند | سازگاری معماری x64 و وابستگی‌ها |
| بیلد خطای CMake می‌دهد | مطابقت `-G` با نسخهٔ Visual Studio نصب‌شده |

### پارامترهای پیکربندی

تمام ثابت‌ها با مقدار پیش‌فرض و توضیحات در [بخش `06 // پیکربندی`](#06--پیکربندی) مستند شده‌اند و در `src/patterns.h` قرار دارند. قبل از تغییر آن‌ها از نسخهٔ اصلی فایل نسخهٔ پشتیبان تهیه کنید.

### فایل خروجی ایجاد نمی‌شود

- مسیر `%LOCALAPPDATA%` را بررسی کنید.
- از سازگاری معماری پردازش و ماژول مطمئن شوید.
- وضعیت اجرای ماژول را در محیط تست بررسی کنید.
- وجود خطاهای وابستگی یا دسترسی را بررسی کنید.

### عملکرد کند یا ناپایدار است

- وضعیت Incremental Scan را در پیکربندی بررسی کنید (`kIncrementalScan`).
- مقادیر `kScanIntervalMs` را با توجه به عملکرد سیستم افزایش دهید.
- تعداد کاندیداهای نگهداری‌شده (`kMaxCandidatesPerCategory`) را کاهش دهید.
- تعداد Threadهای اسکن (`kScanThreads`) را متناسب با CPU تنظیم کنید.

### دقت نتایج پایین است

- داده‌های بیشتری از اجرای عادی برنامه جمع‌آوری کنید (چرخه‌های بیشتر).
- مقادیر مشاهده‌شده را با رفتار واقعی برنامه مقایسه کنید.
- نتایج را با ابزارهای تحلیل مستقل (CE، x64dbg، ReClass) اعتبارسنجی کنید.
- به امتیاز Confidence به‌عنوان نتیجهٔ قطعی تکیه نکنید.

## `13 // محدودیت‌ها`

- **عدم تشخیص نام واقعی آیتم‌ها:** ابزار دستهٔ رفتاری را گزارش می‌کند و الزاماً نام واقعی متغیر را نمی‌شناسد.
- **دقت اولیه:** نتیجهٔ چرخهٔ اول تضمین‌شده نیست.
- **مقادیر Boolean:** دسته‌هایی مانند God، Fly و Invisible ممکن است کاندیداهای اشتباه داشته باشند.
- **EnemyESP:** تشخیص این دسته دقیق نیست و بر اساس فاصلهٔ جفت Position انجام می‌شود، نه فهرست واقعی Entityها.
- **نمونه‌برداری دوره‌ای:** ابزار Hook واقعی روی حلقهٔ Update بازی ندارد و داده‌ها را در بازه‌های زمانی مشخص نمونه‌برداری می‌کند.
- **تغییر نسخه:** به‌روزرسانی برنامه یا بازی ممکن است باعث نامعتبر شدن نتایج قبلی شود.
- **محیط آنلاین:** برای دور زدن سیستم‌های آنتی‌چیت یا مداخله در سرویس‌های آنلاین طراحی نشده است.
- **جایگزین ابزارهای تحلیل نیست:** OffScanner جایگزین Cheat Engine، ReClass یا تحلیل دستی نمی‌شود.
- **تک‌پردازشی:** ماژول فقط پردازشی را که در آن تزریق شده تحلیل می‌کند (Self-Process) و قابلیت اسکن External ندارد.

## `14 // خلاصهٔ سریع`

1. پروژه را با CMake + MSVC Build کنید (بخش `04`).
2. نسخهٔ مناسب ماژول (ASI یا DLL) را برای محیط تست مجاز انتخاب کنید.
3. سازگاری معماری و وابستگی‌ها را بررسی کنید.
4. برنامهٔ هدف را در محیط آفلاین اجرا کنید.
5. اجازه دهید داده‌های کافی جمع‌آوری شوند (حداقل ۶ چرخه ≈ ۳۰ ثانیه).
6. وضعیت تکمیل اسکن را از پیام `All Founded` یا `GetStatus` بررسی کنید.
7. فایل `%LOCALAPPDATA%\<game>_offsets.txt` را باز کنید.
8. کاندیداها را به‌صورت مستقل اعتبارسنجی کنید.

## `15 // مشارکت در پروژه`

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
| ⚡ Incremental Scanning | Hot-region focused incremental scan configuration |
| 🎯 Multiple Categories | Analyzes several types of memory values |
| 🧬 Pointer Chain Scoring | Finds pointer chains up to 5 hops and boosts candidates |
| 🛡️ VEH Trap Detection | Detects guard-page traps and penalizes trapped candidates |
| 🎚️ Calibration | Constrains value ranges from real observed run data |
| 🔥 Hot Value Tracking | Fast polling of top candidates in a dedicated thread |

## `03 // REQUIREMENTS`

### Build Environment

- Windows 10 / 11 (64-bit)
- **Visual Studio 2019/2022/2026 Build Tools** with the "Desktop development with C++" workload (MSVC v14x compiler)
- **CMake 3.20 or newer**
- 64-bit target process

### Optional Analysis Tools

- Cheat Engine
- Process Hacker
- x64dbg
- Compatible ASI Loader

> [!IMPORTANT]
> Use OffScanner only with applications and environments you are authorized to inspect. This project is not intended to bypass anti-cheat protections or interfere with online services.

## `04 // BUILDING FROM SOURCE`

### Option 1: CMake

```bat
git clone https://github.com/N90xByte/OffScanner.git
cd OffScanner
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

> [!NOTE]
> For VS 2026 use `-G "Visual Studio 18 2026"`. The generator name must match your installed Visual Studio version.

### Option 2: Visual Studio IDE

1. Open the project folder via **Open Folder → CMake**.
2. Set Configuration to `Release` and Platform to `x64`.
3. Use `Build → Build All`.

### Build Outputs

```text
build/Release/
├── OffScanner.dll      (~208 KB, x64)
├── OffScanner.asi      (auto-copied copy of the DLL with the ASI extension)
├── OffScanner.lib
└── OffScanner.exp
```

The build is configured with `/W4 /WX` (warnings-as-errors), `/GS` and `/guard:cf`.

### DLL Exports

| Export | Behavior |
|:---|:---|
| `Initialize` | Initialization stub (returns TRUE) |
| `Shutdown` | Stops the scanner and releases all state |
| `GetStatus` | Returns the current scan cycle number (0 = idle) |

## `05 // ARCHITECTURE`

```text
src/
├── dllmain.cpp        Module entry point, main thread, "All Founded" prompt
├── scanner.cpp/.h     Core scan engine: one sampling pass per cycle + multi-cycle history
├── scan_core.h        Cell: a 4-byte word's sample history (ring of 12), int/float by bit pattern
├── scan_classify.h    Rule classifier per cell + structural pass (vec3 runs, pitch after the vector)
├── patterns.h         Config constants, value ranges, category enum
├── memory.cpp/.h      Memory access layer (RPM, regions, exports, sections)
├── veh_trap.cpp/.h    Guard-page trapping + VEH to identify engine-touched pages
├── calibration.cpp/.h Per-category observed value ranges
├── hot_tracker.cpp/.h Fast polling of top candidates (dedicated thread, 100 ms)
├── ce_engine.cpp/.h   Cheat Engine cooperation via Temp files
└── output.cpp/.h      Text report generation, atomic write via MoveFileExW
```

### Scan Cycle

Each cycle performs:

1. **Refresh heap map** — `VehTrap::RefreshHeapRanges()` walks the process heaps; those pages are never sampled and never guarded
2. **Sample** — one read of every committed private region: the stack (the region after a `PAGE_GUARD` page) and heap chunks are skipped; each 4-byte word in a category range becomes a `Cell` and gets one sample
3. **Classify, pass 1** — every cell with a full-enough history is judged on its own 12 samples (holds between drops, changes every sample, int that only rises…) and its ±4-byte twins
4. **Classify, pass 2 (structural)** — hits are sorted by address; a run of three adjacent moving floats is a vec3, the moving float in the ±90 band right after it is the pitch, every other moving float is demoted; then each hit gains +5 per other core field within ±0x40 (max 4) and loses 15 when it has at most one neighbour
5. **Rank** — per category by confidence, then by number of structural neighbours, then by sample count, then by address
6. **Stop check** — once every cell holds a full history (`kMinScanCycles`), the scan ends when the health/ammo/position winners are ≥80% and keep the same address for `kStableCyclesToStop` cycles (`all_founded: true`)

### Confidence System

- Each rule gives a base score: health with a constant twin 95, without 70; stamina 90/70; ammo 95/75; gold 90/75; vec3 85; yaw 85; pitch 85 (70 when the vector is elsewhere); a constant speed setting 45
- Structural pass: +5 per other core field within ±0x40 (capped at 4), −15 for a hit with at most one neighbour; the total is capped at 99
- A constant float is filed under **every** speed band it fits (1.0 is a run speed, a game speed and a jump height all at once); the value alone cannot pick one
- VEH-trapped pages −30%, guard pages −40%
- CE verification grants up to +25% (`kCEConfidenceBonus`)
- Only candidates ≥ `kMinConfidenceWrite` (60) are written

## `06 // CONFIGURATION`

All parameters live in `src/patterns.h` and can be tuned before building:

| Constant | Default | Description |
|:---|:---:|:---|
| `kIncrementalScan` | `true` | After cycle 1, scan hot regions + 25% random regions |
| `kScanIntervalMs` | `5000` | Delay between scan cycles |
| `kMaxCandidatesPerCategory` | `96` | Max retained candidates per category |
| `kMinScanCycles` | `6` | Minimum cycles before early stop is allowed |
| `kMaxScanCycles` | `60` | Hard stop after this many cycles |
| `kStableCyclesToStop` | `3` | Stable cycles required to signal `allFounded` |
| `kScanThreads` | `4` | Parallel scan threads |
| `kReadChunk` | `0x10000` | Memory read chunk size |
| `kMaxRegionScanBytes` | `0x80000` | Max bytes scanned per region |
| `kMaxHotRegions` | `32` | Max retained hot regions |
| `kMaxPointerHops` | `5` | Pointer chain depth |
| `kPointerMaxOffset` | `0x2000` | Max pointer-to-target distance |
| `kMaxBFSNodes` | `100000` | BFS node cap for chain search |
| `kMinConfidenceWrite` | `60` | Minimum confidence to appear in the report |
| `kSingleWinnerConf` | `95` | Single-candidate line score |
| `kCalibrationCycles` | `3` | Cycle at which calibration starts |
| `kHotTrackerMs` | `100` | Fast-poll interval for top candidates |
| `kHotTrackerMinConf` | `70` | Minimum confidence to enter the hot tracker |
| `kPointerChainMinConf` | `60` | Minimum confidence for chain checks |
| `kCEPollMs` | `2000` | CE result-file poll interval |
| `kCEConfidenceBonus` | `25` | CE verification bonus |
| `kTrapIPThreshold` | `5` | Distinct IPs on a page to flag it as a trap |
| `kTrapWatchMs` | `400` | Trap-page watch duration |
| `kEntityPairMinDist` | `0x100` | Min entity-pair distance (enemy ESP) |
| `kEntityPairMaxDist` | `0x10000` | Max entity-pair distance |

### Value Ranges (Heuristic)

| Range | Bounds |
|:---|:---|
| `kHealthRange` | 1.0 – 2000.0 (float) |
| `kStaminaRange` | 1.0 – 500.0 |
| `kRunSpeedRange` | 1.0 – 20.0 |
| `kAnglePitch` | −90 – +90 |
| `kAngleYaw` | −360 – +360 |
| `kJumpRange` | 1.0 – 100.0 |
| `kStealthRange` | 0.0 – 1.0 |
| `kRecoilRange` | 0.0 – 5.0 |
| `kAmmoRange` | 0 – 9999 (int) |
| `kGoldRange` | 0 – 1,000,000,000 (int) |

> Back up `patterns.h` before changing constants. Overly wide ranges raise the false-positive rate.

## `07 // OUTPUT FILES`

### Main report

Path: `%LOCALAPPDATA%\<executable name without extension>_offsets.txt`

### Cheat Engine helper files

```text
%LOCALAPPDATA%\Temp\offscanner_ce_help.lua     (generated script)
%LOCALAPPDATA%\Temp\offscanner_ce_result.txt   (CE analysis result)
```

## `08 // USAGE GUIDE`

### Method 1: ASI Module

For environments using a compatible ASI Loader:

1. Place `OffScanner.asi` in the appropriate ASI module location within your authorized offline test environment.
2. Verify that the loader and target process use compatible x64 architectures.
3. Launch the target application.
4. Allow the application to run normally so the scanner can observe representative value changes.
5. The usual observation period is between **30 seconds and 10 minutes**.
6. The `All Founded` message appears when the scan completes.
7. Check the generated report.

### Method 2: DLL Module in an Authorized Test Environment

The DLL build is intended for analysis and test environments where module loading is permitted.

- Verify that the module architecture matches the target process.
- Monitor module status and report generation through your authorized analysis environment.
- Call `Shutdown` from an external loader to stop the scanner.
- Once analysis is complete, inspect the report under `%LOCALAPPDATA%`.

### Method 3: Cheat Engine Assistance

OffScanner also supports optional Cheat Engine-assisted analysis:

- The module generates the helper file at cycle 2 (only when CE is running).
- Run `offscanner_ce_help.lua` in CE via `Table → Run Script`.
- CE analysis results are written to `offscanner_ce_result.txt`.
- OffScanner checks the result file every **2 seconds** and merges external candidates.
- If Cheat Engine is unavailable, the internal scanning process continues independently.

> External analysis tools should only be used with processes and environments you are authorized to inspect.

## `09 // SCAN CATEGORIES`

OffScanner categorizes candidates according to their observed memory behavior.

| Category | Description | Detection Method |
|:---|:---|:---|
| `health` | Health-related floating-point values | Decreasing float in 1–2000 |
| `stamina` | Stamina-related values | Fast-decreasing float |
| `ammo` | Ammunition-related value pairs | Int-pair pattern `cur<=max` |
| `gold` | Currency-like integer values | Increasing int |
| `decrease_int` | Integer values that decrease | Observed decrease |
| `increase_float` | Floating-point values that increase | Observed increase |
| `position_vec3` | Three-dimensional position candidates | 2- or 3-axis vec3 change |
| `view_matrix` | Camera matrix candidates | Orthonormal 4x4 + Det≈1 |
| `angle_pitch` | Vertical camera angle | Float change within ±90 |
| `angle_yaw` | Horizontal camera angle | Float change within ±360 |
| `no_reload` | Reload-related candidates | Value ≥1 with zero neighbor |
| `no_recoil` | Recoil-related candidates | Small oscillating float |
| `run_speed` | Movement speed candidates | Float change within 1–20 |
| `game_speed` | Game timing candidates | Float near 1.0 |
| `god_mode` | Boolean near health data | bool within ±16 bytes of Health |
| `fly_mode` | Boolean near position data | bool within ±64 bytes of Position |
| `jump_height` | Jump-related floats | float near Position |
| `invisible` | Visibility-related candidates | bool farther from Health |
| `stealth` | Stealth-related values | Float change within 0–1 |
| `no_fog` | Environment rendering candidates | bool near ViewMatrix |
| `no_grass` | Environment rendering candidates | bool farther from ViewMatrix |
| `enemy_esp` | Entity-position-related candidates | Position pairs with plausible stride |

> [!NOTE]
> Category names represent behavioral classifications, not guaranteed identification of the actual game variable. Candidate accuracy depends on the target application and observed behavior.

## `10 // OUTPUT FORMAT`

Example report structure:

```text
# OffScanner dump
# process: game.exe
# module base: 0x140000000
# cycles: 9
# elapsed: 47000 ms
# all_founded: true
# ce_available: false

health offset = 0x1A2B3C4 /96% (val=87.50)  # decreased
ammo offset = 0x2B4C5D8 /95% (val=24)  # int pair (cur<=max)
gold offset = 0x3C5D6E8 /71% (val=1250)
position_vec3 offset = 0x6F8A9B0 /85% (val=-104.23)
view_matrix offset = 0x7A9BAC0 /80%
angle_pitch offset = 0x8BACBD0 /62% (val=-32.40)
angle_yaw offset = 0x9CBDCE0 /60% (val=152.75)
```

### Understanding the Output

| Field | Meaning |
|:---|:---|
| `offset` | Candidate offset relative to the main module base — heap candidates carry a `# heap-abs` note and report the absolute address |
| `confidence` | Heuristic candidate confidence score |
| `val` | Last observed value |
| `# note` | Selection reason (decrease, increase, pattern, chain, trap, behavioral history…) |
| `cycles` | Number of scan cycles |
| `elapsed` | Reported scan duration |
| `all_founded` | Scan completion indicator |
| `ce_available` | Cheat Engine assistance availability |

### Candidate Selection

- Candidates below **60%** confidence are not written to the output file.
- If a single candidate reaches **95%** confidence or higher, only that candidate is recorded (a runner-up above 80% is included as a comment).
- Otherwise, up to three candidates may be listed on the same line.
- File writing is **atomic** (tmp + `MoveFileExW`); partial reports never hit the disk.

> The sample values are illustrative and are not verified offsets for a specific game.

## `11 // DETECTION & ACCURACY`

The following ranges are documented in the project guide. They are heuristic estimates, not independently benchmarked accuracy measurements.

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

## `12 // TROUBLESHOOTING`

| Problem | Suggested Check |
|:---|:---|
| No output file | Module status and write permissions under `%LOCALAPPDATA%` |
| Empty report | Verify that scanning completed (minimum 6 cycles) |
| Low confidence | Collect more representative observations |
| Slow performance | Disable `kIncrementalScan` or raise `kScanIntervalMs` |
| Missing CE results | Verify CE availability and Lua script execution |
| Application crash | Check x64 architecture compatibility and dependencies |
| CMake build error | Match `-G` to your installed Visual Studio version |

### Configuration Parameters

All constants with defaults and descriptions are documented in [section `06 // CONFIGURATION`](#06--configuration) and defined in `src/patterns.h`. Back up the file before making changes.

### Output File Is Not Created

- Check that `%LOCALAPPDATA%` is accessible.
- Verify that the module and target process use compatible architectures.
- Check module status in the authorized test environment.
- Review dependency and permission errors.

### Slow or Unstable Performance

- Review the Incremental Scan configuration (`kIncrementalScan`).
- Increase `kScanIntervalMs` in relation to system performance.
- Reduce the number of retained candidates (`kMaxCandidatesPerCategory`).
- Tune the scan thread count (`kScanThreads`) to your CPU.

### Low Detection Confidence

- Collect more representative runtime observations (more cycles).
- Compare detected values with actual application behavior.
- Validate candidates using independent analysis tools (CE, x64dbg, ReClass).
- Do not treat confidence scores as definitive results.

## `13 // LIMITATIONS`

- **No item-name identification:** The scanner reports behavioral categories, not necessarily the actual variable name.
- **Initial accuracy:** First-cycle results are not guaranteed to be accurate.
- **Boolean values:** Categories such as God, Fly, and Invisible may contain false positives.
- **EnemyESP:** Detection is not precise and is based on position-pair distances rather than an actual entity list.
- **Periodic sampling:** The tool does not install a real hook into the game's update loop. It samples values periodically.
- **Version changes:** Application or game updates may invalidate previously identified candidates.
- **Online environments:** The project is not intended to bypass anti-cheat systems or interfere with online services.
- **Not a replacement for analysis tools:** OffScanner does not replace Cheat Engine, ReClass, or manual reverse engineering.
- **Self-process only:** The module analyzes the process it is injected into (self-process) and has no external scanning capability.

## `14 // QUICK START`

1. Build with CMake + MSVC (section `04`).
2. Choose the appropriate module format (ASI or DLL) for your authorized test environment.
3. Verify architecture compatibility and dependencies.
4. Launch the target application in an offline environment.
5. Allow enough runtime observations to be collected (minimum 6 cycles ≈ 30 seconds).
6. Check completion via the `All Founded` message or `GetStatus`.
7. Open `%LOCALAPPDATA%\<game>_offsets.txt`.
8. Independently validate the relevant candidates.

## `15 // CONTRIBUTING`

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

## `16 // PROJECT IDENTITY`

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
