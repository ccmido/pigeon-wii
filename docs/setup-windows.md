# تجهيز حاسوب Windows للمرحلة 0

الهدف: أن تبني المثال `samples/hello3d` على حاسوبك وتشغّله في Dolphin، وأن تصل أزرار جهاز Wii والنانشك إليه.
كل البرامج هنا مجانية. الخطوات من 1 إلى 4 تُعمل مرة واحدة فقط.

## 1. تثبيت devkitPro

1. نزّل أحدث `devkitProUpdater-*.exe` من صفحة الإصدارات الرسمية:
   <https://github.com/devkitPro/installer/releases>
2. شغّله، واختر **Wii Development** فقط من قائمة المكونات، واترك مسار التثبيت `C:\devkitPro` كما هو.
3. أعد تشغيل الحاسوب بعد التثبيت.
4. افتح **MSys2** من قائمة ابدأ (داخل مجلد devkitPro). كل الأوامر التالية تُكتب في هذه النافذة.

تحديث الحزم وتثبيت ما تحتاجه GRRLIB وgit (اضغط Enter أو `Y` عند السؤال):

```bash
pacman -Syu
pacman -S --needed wii-dev ppc-libpng ppc-freetype ppc-libjpeg-turbo git make
```

إذا طلب `pacman -Syu` إغلاق النافذة، أغلقها وافتح MSys2 من جديد وأعد الأمر نفسه.

للتأكد:

```bash
echo $DEVKITPPC
```

يجب أن يظهر مسار مثل `/opt/devkitpro/devkitPPC`.

## 2. تثبيت GRRLIB 4.6.1

GRRLIB تُبنى من المصدر. في نافذة MSys2:

```bash
cd ~
git clone --depth 1 --branch v4.6.1 https://github.com/GRRLIB/GRRLIB
make -C GRRLIB/GRRLIB clean all install
```

آخر الأسطر يجب أن تكون بلا `error`.

## 3. جلب مستودع pigeon-wii

في MSys2، يمثَّل القرص `C:` بـ `/c/`. مثلاً إذا أردت المشروع في `C:\Users\Ahmed\pigeon-wii`:

```bash
cd /c/Users/Ahmed
git clone https://github.com/ccmido/pigeon-wii
cd pigeon-wii
```

إذا كان مجلد `pigeon-wii` موجوداً عندك من قبل وفارغاً، ادخل إليه ثم:

```bash
git clone https://github.com/ccmido/pigeon-wii .
```

(إذا لم يكن فارغاً، انقل ما فيه إلى مكان آخر أولاً.)

لتجربة فرع المرحلة 0 قبل دمجه:

```bash
git checkout phase0-setup
```

## 4. بناء المثال

```bash
make -C samples/hello3d
```

النتيجة ملف `samples/hello3d/hello3d.dol`. يجب ألا تظهر كلمة `warning` في الناتج.

## 5. تثبيت Dolphin وتشغيل المثال

1. نزّل أحدث إصدار من <https://dolphin-emu.org/download/> وفك الضغط.
2. افتح Dolphin، ثم **File > Open** واختر `hello3d.dol`.

### ربط جهاز Wii الحقيقي (للتحقق من معيار القبول)

1. في Dolphin: **Controllers**، ثم تحت **Wii Remotes** اختر لـ Wii Remote 1 الخيار **Real Wii Remote**، وفعّل **Continuous Scanning**.
2. ركّب النانشك في جهاز Wii.
3. اضغط الزرين **1** و**2** معاً في جهاز Wii (أو الزر الأحمر تحت الغطاء الخلفي). إذا لم يُربط، أضفه أولاً من إعدادات Bluetooth في Windows، ثم أعد المحاولة.

بديل سريع دون الجهاز الحقيقي: اختر **Emulated Wii Remote**، ثم **Configure** واجعل **Extension** = Nunchuk، واربط الأزرار بلوحة المفاتيح.

## 6. ماذا يجب أن ترى

| الفعل | النتيجة المتوقعة |
|---|---|
| تشغيل `hello3d.dol` | سماء زرقاء ومكعب يدور، وعنوان `PIGEON-WII PHASE 0` |
| ربط جهاز Wii | `WII REMOTE: CONNECTED` بالأخضر |
| تركيب النانشك | `NUNCHUK: CONNECTED` بالأخضر |
| ضغط **A** | يتغير لون المكعب، وتظهر `A` في سطر `HELD` |
| الضغط المستمر على **B** | المكعب ينزل ("نقرة") وتظهر `B` |
| الضغط المستمر على **Z** في النانشك | المكعب يدور أسرع وتظهر `Z` |
| **HOME** | الخروج من المثال |

إذا نجحت كل الأسطر، فالمرحلة 0 مقبولة. أرسل لي أي سطر لم ينجح مع ما ظهر على الشاشة.
