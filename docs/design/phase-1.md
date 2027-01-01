# المرحلة 1: الإدخال وشاشة المعايرة — مذكرة التصميم

**الحالة:** وافق عليها أحمد في 1 يناير 2027، مع النقاط الثلاث في القسم 12.
**المرجع:** خطة العمل بتاريخ 20 ديسمبر 2026، المتطلبات و-1 و و-2 و و-20 و و-22.

## 1. ما ستحصل عليه

ملف `pigeon-wii.dol` واحد، فيه:

- شاشة معايرة تعرض قيم g للجهازين مباشرة، مع الأزرار وعدّاد الإطارات.
- توقف تلقائي ورسالة عند انفصال Wii Remote أو النانشك.
- تسجيل رفرفاتك في ملفات CSV نضبط بها المرحلة 2.

لا توجد حمامة ولا طيران بعد. شاشة اللعب فارغة مؤقتاً، وفيها عدّاد إطارات يتوقف عند الإيقاف المؤقت، فترى بعينك أن اللعبة توقفت.

## 2. تغطية المتطلبات

| المتطلب | في المرحلة 1 | مؤجل |
|---|---|---|
| و-1 | كاملاً | — |
| و-2 | كاملاً، والتجربة أثناء الطيران تُعاد في المرحلة 3 | — |
| و-20 | قيم g والأزرار | الضربات المكتشفة والعتبات: المرحلة 2، ومكانها محجوز على الشاشة |
| و-22 | زر + وزر Home كاملان. زر − يصفّر عدّاد شاشة اللعب | إعادة الحمامة لنقطة البداية: المرحلة 3 |

ونلتزم من الآن بالمتطلبات ن-1 و ن-4 و ن-5 و ن-6.

## 3. الأزرار

| الزر | شاشة اللعب | شاشة المعايرة |
|---|---|---|
| 1 | فتح المعايرة | العودة إلى اللعب |
| + | إيقاف مؤقت ومتابعة | — |
| − | تصفير | — |
| Home | خروج | خروج |
| يمين / يسار | — | اختيار نوع التسجيل |
| A | — | بدء التسجيل أو إنهاؤه |
| أعلى / أسفل | — | محجوزان لتعديل العتبات (و-21، المرحلة 2) |

A والأسهم في شاشة المعايرة اقتراح مني، لأن الخطة لا تحدد زراً للتسجيل.

## 4. الانفصال (و-2)

- عند انفصال أي من الجهازين تتوقف اللعبة في الإطار نفسه الذي تبلّغ فيه المكتبة عن الانفصال، وتظهر رسالة باسم الجهاز المفقود.
- عند عودته ننتظر 30 إطاراً سليماً متتالياً (نصف ثانية)، ثم تتابع اللعبة وحدها. الانتظار يمنع التقطع أثناء إعادة الربط.
- إذا كنت قد أوقفت اللعبة بزر + قبل الانفصال، تبقى متوقفة بعد العودة.
- بعد ربط Wii Remote نتجاهل ضغطات الأزرار نصف ثانية، لأن الربط نفسه يتم بالضغط على 1 و2، وزر 1 يفتح المعايرة.
- في شاشة المعايرة تبقى الشاشة مفتوحة ويظهر `NOT FOUND` بجانب الجهاز المفقود. وإن كان تسجيل جارياً فإنه يُلغى ولا يُحفظ.

## 5. التسجيل

### الطريقة

1. تختار النوع، وتضغط A، فيبدأ عدّ تنازلي من 3 ثوانٍ حتى لا تدخل حركة الضغط في التسجيل.
2. يُسجَّل 15 ثانية ويتوقف وحده. الضغط على A قبل ذلك ينهيه ويحفظه.
3. تبقى القراءات في ذاكرة ثابتة أثناء التسجيل، ثم تُكتب دفعة واحدة على بطاقة SD بعد انتهائه. قد تتجمد الشاشة لحظة مع كلمة `SAVING`، وهذا هو الموضع الوحيد المسموح فيه بذلك.

### الأنواع

| الاسم في الملف | ما تفعله | ضربات متوقعة |
|---|---|---|
| `RIGHT` | 10 ضربات باليد اليمنى فقط | 10 يمين |
| `LEFT` | 10 ضربات باليد اليسرى فقط | 10 يسار |
| `BOTH` | 10 ضربات باليدين معاً | 10 لكل يد |
| `STRONG` | 10 ضربات قوية باليدين معاً | 10 لكل يد |
| `SLOW` | تحريك اليدين ببطء للأعلى والأسفل | 0 |
| `STILL` | ثبات، ثم إمالة للأمام، ثم عودة للأفق | 0 |

معرفة العدد المتوقع هي ما يسمح لـ QA بقياس "9 من 10" في المرحلة 2. و`STRONG` يكشف تشبع حساس النانشك (و-4).

### الملف

المسار `sd:/pigeon/RIGHT-01.CSV`. يزيد الرقم وحده ولا يُستبدل ملف موجود.

```text
frame,wx,wy,wz,nx,ny,nz,buttons
0,0.012,-0.034,1.003,0.021,0.010,0.987,0
```

- `w` = Wii Remote، و`n` = Nunchuk، والقيم بوحدة g.
- `frame` يبدأ من 0 ويعدّ إطارات الشاشة الحقيقية، فأي إطار ضائع يظهر كقفزة في الرقم.
- `buttons` عدد عشري من بتات `BTN_*` في القسم 8.

### إخراج الملفات إلى الحاسوب

ينشئ Dolphin بطاقة SD وهمية ويمكنه مزامنتها مع مجلد عادي. في إعدادات Wii داخل Dolphin نفعّل إدخال البطاقة والكتابة عليها والمزامنة التلقائية مع المجلد. بعد إيقاف اللعبة يُنتظر أن تظهر الملفات في:

```text
%APPDATA%\Dolphin Emulator\Load\WiiSDSync\pigeon\
```

المجلد موجود على حاسوبك وهو فارغ الآن. لم تُجرَّب المزامنة بعد، وهي أول ما نتحقق منه. ننسخ بعدها الملفات إلى `tests/data/`.

اخترت بطاقة SD بدل سجل Dolphin النصي لأن الطريقة نفسها تعمل على جهاز Wii الحقيقي (ن-8)، ولأن `libfat` مثبتة ومستعملة أصلاً مع GRRLIB، فلا مكتبة جديدة. ولا يخالف هذا ن-7: البرنامج **يكتب** ملفاً ولا يحتاج أي ملف ليعمل. وبدون بطاقة يعمل كل شيء إلا الحفظ، وتظهر `NO SD CARD`.

## 6. شاشة المعايرة

النصوص بالإنجليزية لأن الخط المدمج لا يحوي حروفاً عربية.

```text
CALIBRATION                     FPS 60

WII REMOTE (RIGHT)   CONNECTED
X  +0.01  [------|------]
Y  -0.03  [------|------]
Z  +1.00  [------|---#--]

NUNCHUK (LEFT)       CONNECTED
X  +0.02  [------|------]
Y  +0.01  [------|------]
Z  +0.99  [------|---#--]

BUTTONS: B Z
FLAPS / THRESHOLDS: PHASE 2

REC: RIGHT (1/6)
SD OK

LEFT/RIGHT KIND   A RECORD
1 BACK   HOME EXIT
```

الشريط يعرض من ‎−4 إلى ‎+4 g، والأرقام تُعرض كما هي دون قص.

## 7. الملفات وأصحابها

| الملف | المالك | المحتوى في المرحلة 1 |
|---|---|---|
| `Makefile` | QA | مأخوذ من `samples/hello3d` |
| `source/main.c` | Architect | التهيئة والحلقة وحالات اللعبة |
| `source/player.h` | Architect | `player_t`، بقناة وإدخال ومنطقة شاشة فقط الآن |
| `source/tuning.h` | مشترك | ثوابت القسم 9 |
| `source/input.c/.h` | Input | قراءة WPAD |
| `source/record.c/.h` | Input | ذاكرة التسجيل وكتابة CSV |
| `source/debug.c/.h` | Input | محتوى شاشة المعايرة |
| `source/render.c/.h` | Graphics | بداية الإطار ونهايته، نص، شريط، عدّاد FPS |
| `data/font.png` | Graphics | نسخة من خط hello3d مع رخصته |
| `tests/` | QA | اختبارات الحاسوب |
| `docs/tests/phase-1.md` | QA | ورقة اختبارك اليدوي |

**تغييران يحتاجان موافقتك:**

- `record.c/.h` غير موجود في بنية الخطة. فصلته حتى لا تختلط الكتابة على SD بقراءة الحساسات.
- `debug.c/.h` موجود في الخطة، لكن بلا مالك في `AGENTS.md`. أقترح Input Engineer، مع الرسم عبر `render.h` فقط.

لا نُنشئ الآن ملفات فارغة لـ `flap` و`pigeon` و`world` و`camera`. كل ملف يأتي في مرحلته.

## 8. الواجهات

`input.h`، بلا أي نوع من libogc حتى يمكن استعماله في اختبارات الحاسوب:

```c
typedef struct { float x, y, z; } gvec_t;            /* in g */

enum {
    BTN_A     = 1 << 0,  BTN_B    = 1 << 1,
    BTN_1     = 1 << 2,  BTN_2    = 1 << 3,
    BTN_PLUS  = 1 << 4,  BTN_MINUS = 1 << 5,
    BTN_HOME  = 1 << 6,
    BTN_UP    = 1 << 7,  BTN_DOWN = 1 << 8,
    BTN_LEFT  = 1 << 9,  BTN_RIGHT = 1 << 10,
    BTN_Z     = 1 << 11, BTN_C    = 1 << 12
};

typedef struct {                         /* what the hardware says */
    bool     remote_ok, nunchuk_ok;
    gvec_t   remote_g, nunchuk_g;
    uint32_t held;
} input_raw_t;

typedef struct {
    gvec_t   remote_g, nunchuk_g;        /* zero while disconnected */
    uint32_t held, down, up;             /* BTN_* bits */
    bool     remote_ok, nunchuk_ok;      /* this frame */
    uint16_t remote_frames;              /* frames since the remote came */
    uint16_t stable_frames;              /* frames in a row with both ok */
    bool     ready;                      /* false at once on loss, true after
                                            INPUT_READY_FRAMES good frames */
} input_t;

void input_init(void);
void input_scan(void);                   /* once per frame, all channels */
void input_read(int chan, input_t *in);  /* once per frame per player */
void input_update(input_t *in, const input_raw_t *raw); /* pure logic, tested
                                                           on the PC */
```

`record.h`:

```c
typedef enum { REC_RIGHT, REC_LEFT, REC_BOTH, REC_STRONG,
               REC_SLOW, REC_STILL, REC_KIND_COUNT } rec_kind_t;
typedef enum { REC_IDLE, REC_COUNTDOWN, REC_RUNNING, REC_SAVE_PENDING,
               REC_SAVED, REC_CANCELLED, REC_NO_SD, REC_ERROR } rec_state_t;

typedef struct {
    uint32_t frame;
    gvec_t   remote_g, nunchuk_g;
    uint32_t buttons;
} rec_sample_t;

bool        record_init(void);                       /* mounts SD once */
void        record_start(rec_kind_t kind);
void        record_stop(void);                       /* keep and save */
void        record_cancel(void);                     /* throw away */
void        record_update(const input_t *in, uint32_t frame);
bool        record_save(void);                       /* blocking SD write */
rec_state_t record_state(void);
bool        record_busy(void);                       /* countdown or running */
int         record_frames_left(void);
const char *record_last_file(void);
const char *record_kind_name(rec_kind_t kind);
int         record_format_line(char *out, size_t size, const rec_sample_t *s);
```

`render.h`:

```c
typedef struct { int x, y, w, h; } region_t;         /* one per player */

void  render_init(void);
void  render_text(const region_t *r, int x, int y, uint32_t rgba,
                  const char *text);
void  render_bar(const region_t *r, int x, int y, float value, float range);
void  render_end_frame(void);
uint32_t render_frame(void);                         /* display frame number */
float render_fps(void);
void  render_exit(void);
```

`debug.h`:

```c
void debug_update(const input_t *in, uint32_t frame);
void debug_draw(const region_t *r, const input_t *in);
void debug_leave(void);                  /* drops a recording in progress */
```

`player.h`:

```c
typedef struct {
    int      chan;
    bool     active;
    input_t  in;
    region_t region;
} player_t;
```

`main.c` يملك `player_t players[4]`، واللاعب 0 وحده نشط. حالات اللعبة: `PLAY` و`PAUSED` و`CALIBRATION`. الانفصال ليس حالة رابعة، بل شرط فوقها (`!in.ready`)، فنعود دائماً إلى الحالة السابقة.

ترتيب الإطار: `input_scan` ← `input_read` لكل لاعب نشط ← تحديث الحالة ← الرسم ← `render_end_frame`.

التسجيل للاعب واحد في كل مرة، فذاكرته واحدة وليست لكل لاعب.

## 9. ثوابت `tuning.h`

| الثابت | القيمة | السبب |
|---|---|---|
| `INPUT_READY_FRAMES` | 30 | نصف ثانية قبل المتابعة |
| `REC_COUNTDOWN_FRAMES` | 180 | 3 ثوانٍ |
| `REC_MAX_FRAMES` | 900 | 15 ثانية، وحوالي 29 كيلوبايت ذاكرة ثابتة |
| `DEBUG_BAR_RANGE_G` | 4.0f | أوسع من مدى الحساسين |

هذه قيم بداية. لا توجد عتبات رفرفة في هذه المرحلة.

## 10. المخاطر

- **القراءة مرة في الإطار.** نحتفظ بآخر قراءة في كل إطار (60 في الثانية) كما تطلب و-1. إن وصلت من الجهاز أكثر من قراءة بين إطارين ضاعت الأقدم. إن ظهر في التسجيلات أن الضربات السريعة ناقصة، ننتقل إلى قراءة كل العينات بـ `WPAD_ReadPending`، داخل `input.c` فقط.
- **نانشك غير أصلي.** قد تكون بيانات معايرته خاطئة فتظهر قيم g غريبة. العلامة: جهاز ثابت لا يعطي مجموعاً قريباً من 1 g.
- **المحاكاة بلوحة المفاتيح.** تسجيلاتها لا تفيد. يجب أن يكون Dolphin على **Real Wii Remote**.
- **البناء.** نُبقي `-std=gnu99` كما في hello3d وأمثلة GRRLIB، ونكتب كودنا بـ C99.

## 11. كيف نقبل المرحلة

**QA على الحاسوب:** بناء دون تحذيرات، واختبار `record_format_line`، وفحص أن لا أرقام سحرية ولا حجز ذاكرة في حلقة الإطار. لا يوجد مترجم gcc للحاسوب عندك الآن (الموجود لـ Wii فقط)، فإما نثبته بموافقتك أو نشغّل الاختبارات في مكان آخر.

**يحتاج أحمد:**

1. هز Wii Remote وحده يغيّر أرقامه فقط، وكذلك النانشك (و-1).
2. العدّاد ثابت على 60 (ن-1).
3. نزع النانشك في شاشة اللعب يوقف العدّاد ويظهر الرسالة، وإعادته تتابع اللعب (و-2).
4. الأزرار + و − و Home و 1 تعمل كما في القسم 3 (و-20، و-22).
5. تسجيلان من كل نوع، أي 12 ملفاً، تظهر على الحاسوب.

## 12. قرارات مطلوبة من أحمد

1. هل توافق على `record.c/.h`، وعلى أن يملك Input Engineer ملف `debug.c/.h`؟
2. هل توافق على حفظ التسجيلات عبر بطاقة SD، وعلى أزرار التسجيل (A ويمين/يسار)؟
3. هل نثبت gcc للحاسوب داخل MSys2 من أجل اختبارات QA؟ المرحلة 2 تعتمد عليه أكثر.

الأسئلة المفتوحة في الخطة (اتجاه الدوران، الدوران في الانزلاق، المشي، الصوت، حفظ العتبات) لا توقف هذه المرحلة. يُحسم حفظ العتبات قبل المرحلة 2، واتجاه الدوران والدوران في الانزلاق قبل المرحلة 3.
