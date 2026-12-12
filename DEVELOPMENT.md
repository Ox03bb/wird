<div dir="rtl">

# دليل المطورين

يشرح هذا الدليل إعداد بيئة التطوير، وبناء وِرْد من المصدر، وتشغيل الاختبارات، والتعرّف على مكونات المشروع. تعليمات التثبيت للمستخدمين موجودة في [README.md](./README.md).

## المتطلبات

- CMake 3.21 أو أحدث.
- مترجم C++ يدعم C++17.
- Qt 6.5 أو أحدث، مع الوحدات `Core` و`Network` و`Gui` و`Qml` و`Quick` و`QuickControls2`.
- وحدة Qt Test عند بناء الاختبارات.

## البناء والتشغيل

من جذر المستودع:

```sh
cmake -S . -B build -DWIRD_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/wird
```

يشغّل تطبيق `wird` خدمة `wird-daemon` عند الحاجة. لا يلزم تشغيل الخدمة يدويًا أثناء الاستخدام العادي.

### ملفات إصدارات المثبّت

خيار التثبيت المباشر في `install.sh` ينزّل ملفًا مضغوطًا من أحدث إصدار في GitHub، بينما يبقى البناء من المصدر هو الخيار الافتراضي داخل سكربتات التكامل. يجب أن يحتوي الإصدار على ملف لكل تكامل ومعمارية مدعومة، بالاسم `wird-linux-<architecture>-<integration>.tar.gz`؛ القيم المدعومة حاليًا هي `x86_64` أو `aarch64` للمعمارية، و`plasma` أو `quickshell` للتكامل.

يجب أن يكون جذر الأرشيف جذر تثبيت CMake، وأن يحتوي على `libexec/wird/wird-daemon` وملفي `lib/qt6/qml/WirdClient/qmldir` و`lib/qt6/qml/WirdUI/qmldir`. لا ينشئ المستودع حاليًا ملفات الإصدارات هذه تلقائيًا.

### خيارات CMake

| الخيار | الافتراضي | الوصف |
| --- | --- | --- |
| `BUILD_APP` | `ON` | يبني تطبيق سطح المكتب المستقل `wird`. |
| `BUILD_DAEMON` | `ON` | يبني خدمة الخلفية `wird-daemon`. |
| `BUILD_CLIENT` | `ON` | يبني وحدة QML المشتركة `WirdClient`. |
| `BUILD_WIDGET` | Linux: `ON`، غير ذلك: `OFF` | يضيف ملفات QML ومدخل Quickshell إلى التثبيت. |
| `BUILD_PLASMA_WIDGET` | `OFF` | يبني ويثبت حزمة KDE Plasma 6؛ يتطلب `BUILD_DAEMON`. |
| `WIRD_BUILD_TESTS` | `OFF` | يبني اختبارات المشروع. |
| `WIRD_DEV_TOOLS` | `OFF` | يبني أدوات المطور، مثل جولة لقطات الشاشة. |

مثال لبناء خدمة الخلفية فقط:

```sh
cmake -S . -B build-daemon \
  -DBUILD_APP=OFF \
  -DBUILD_CLIENT=OFF \
  -DBUILD_WIDGET=OFF \
  -DBUILD_DAEMON=ON
cmake --build build-daemon --parallel
```

## الاختبارات

تُبنى الاختبارات باستخدام `WIRD_BUILD_TESTS=ON`، ثم تُشغّل عبر CTest:

```sh
cmake -S . -B build -DWIRD_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

تغطي مجموعات الاختبارات منطق النواة، وبروتوكول IPC، واتصال العميل بالخدمة.

## البنية المعمارية

يتكون المشروع من مكونات مترابطة تتواصل واجهاتها مع الخدمة عبر IPC محلي:

| المكون | المسار | المسؤولية |
| --- | --- | --- |
| النواة | `core/` | منطق نموذج القرآن والتقدّم والإعدادات والتذكيرات. |
| الخدمة الخلفية | `daemon/` | إدارة الحالة وحفظها وإرسال إشعارات النظام. |
| العميل | `client/` | الاتصال بالخدمة وتوفير واجهات مناسبة لـ QML. |
| واجهة المستخدم | `app/` و`widget/` | التطبيق المستقل وواجهة أداة سطح المكتب. |
| التكاملات | `integrations/` | دعم KDE Plasma 6 وQuickshell. |

يتبادل العميل والخدمة رسائل NDJSON عبر مقبس محلي. يشرح [توثيق بروتوكول IPC](./shared/PROTOCOL.md) صيغة الرسائل، والمراجعات، والأحداث، والمصادقة المحلية.

## هيكل المجلدات

```text
app/                  تطبيق Qt/QML المستقل
client/               عميل IPC ووحدة WirdClient
core/                 المنطق والبيانات الأساسية
daemon/               الخدمة الخلفية
data/                 بيانات القرآن
design/assets/        صور واجهة README
integrations/plasma/  تكامل KDE Plasma 6
integrations/quickshell/
                      تكامل Quickshell
shared/               بروتوكول IPC ومسارات الحالة المشتركة
tests/                اختبارات C++ وQt
tools/                أدوات المطور
widget/               مدخل Quickshell
```

</div>
