# pigeon-wii

لعبة homebrew ثلاثية الأبعاد لجهاز Nintendo Wii تحاكي حياة حمامة.
يطير اللاعب برفرفة ذراعيه: **جهاز Wii Remote هو الجناح الأيمن** (B = الرأس: نقر وحمل)،
و**النانشك هو الجناح الأيسر** (Z = الأرجل: هبوط وإمساك ومشي).

A 3D homebrew Nintendo Wii game about the life of a pigeon. The player flaps
both arms to fly: Wii Remote = right wing, Nunchuk = left wing.

## الحالة

**المرحلة 6: التجربة والضبط.** درس قصير للاعب الجديد يتعلم قوته، وأصوات مولّدة في الكود.
التصميم في [docs/design/phase-6.md](docs/design/phase-6.md)
وورقة الاختبار في [docs/tests/phase-6.md](docs/tests/phase-6.md)،
والتشغيل على Wii في [docs/run-on-wii.md](docs/run-on-wii.md).

الهدف الأول نموذج أولي للطيران والتحكم، لاعب واحد، والكود مبني ليقبل حتى 4 لاعبين لاحقاً.
القصة تأتي بعد ذلك.

## الأدوات

- devkitPro: devkitPPC + libogc (فيها wiiuse لجهاز Wii والنانشك)
- GRRLIB 4.6.1 للرسم ثلاثي الأبعاد
- محاكي Dolphin للتجربة، وجهاز Wii Remote حقيقي مع نانشك

## البدء

- تجهيز حاسوب Windows خطوة بخطوة: [docs/setup-windows.md](docs/setup-windows.md)
- البناء:

```bash
make                                    # اللعبة، مع devkitPro مثبت
make -C tests                           # اختبارات الحاسوب، مع gcc
make -C samples/hello3d                 # مثال المرحلة 0
tools/docker-build.sh samples/hello3d   # على Linux عبر صورة devkitPro الرسمية في Docker
```

## الفريق

خمسة وكلاء متخصصين لـ Claude Code في `.claude/agents/`:
Wii Architect وInput Engineer وGame Physics Engineer وGraphics Engineer وQA Engineer.
طريقة عملهم في كل مرحلة مكتوبة في [AGENTS.md](AGENTS.md).

## هيكل المستودع

```text
.claude/agents/     تعريفات الوكلاء الخمسة
AGENTS.md           قواعد العمل والمراحل
source/             كود اللعبة
tests/              اختبارات الحاسوب
docs/               التثبيت والتصميم وأوراق الاختبار
samples/hello3d/    مثال المرحلة 0
tools/              سكربتات البناء
```
