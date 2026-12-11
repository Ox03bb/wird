# تكامل KDE Plasma 6

يوفر هذا التكامل أداة Plasma أصلية تستخدم واجهة Wird ووحدات QML والخدمة الخلفية نفسها الموجودة في التطبيق وتكامل Quickshell. يثبت السكربت الأداة للمستخدم الحالي باستخدام `kpackagetool6`، فتظهر في قائمة أدوات Plasma ضمن **إضافة عناصر واجهة**. لا يحتاج البناء إلى KDE Frameworks؛ يتطلب التشغيل Plasma 6 وQt 6.5 أو أحدث.

## التثبيت

من جذر المستودع شغّل:

```sh
bash integrations/plasma/install.sh
```

يبني السكربت خدمة Wird ووحدات QML إلى `~/.local/opt/wird-plasma`، ويسجل الأداة للمستخدم الحالي. يضيف أيضاً مسار وحدات QML إلى بيئة جلسة Plasma؛ سجّل الخروج ثم الدخول ليحمّل `plasmashell` هذا المسار.

بعدها أضف **وِرْد** من وضع تحرير سطح المكتب عبر **إضافة عناصر واجهة**. لتجربته في نافذة مستقلة دون إضافته لسطح المكتب:

```sh
QML_IMPORT_PATH="$HOME/.local/opt/wird-plasma/lib/qt6/qml" \
QML2_IMPORT_PATH="$HOME/.local/opt/wird-plasma/lib/qt6/qml" \
  plasmoidviewer --applet org.wird.daily --formfactor application
```

## التحديث والإزالة

بعد تعديل ملفات المشروع، حدّث التكامل دون إعادة تثبيته:

```sh
bash integrations/plasma/update.sh
```

لإزالة أداة Plasma وملفات التشغيل الخاصة بها:

```sh
bash integrations/plasma/uninstall.sh
```

تحذف الإزالة فقط حزمة الأداة التي سجلها التكامل، مجلد التشغيل الموثق، وملف بيئة Plasma الذي أنشأه. إذا لم يكن مجلد التشغيل موثقاً، تزيل الحزمة وتترك المجلد كما هو. لا تحذف إعدادات التقدم والقراءة. سجّل الخروج ثم الدخول بعد التحديث أو الإزالة لإعادة تحميل بيئة Plasma.

| المتغير | الوصف |
| --- | --- |
| `WIRD_PLASMA_PREFIX` | مجلد التشغيل الخاص؛ الافتراضي `~/.local/opt/wird-plasma`. يجب أن يكون مجلداً مخصصاً باسم `wird-plasma` داخل مجلد المنزل. |
| `BUILD_DIR` | مجلد بناء CMake؛ الافتراضي `${XDG_CACHE_HOME:-~/.cache}/wird/plasma-build`. |

تستخدم السكربتات صياغة Bash؛ شغّلها باستخدام `bash` كما في الأمثلة، وليس `sh`. إذا كان تثبيت سابق قد سجّل الأداة ولم يثبت ملفات التشغيل، أعد تشغيل `bash integrations/plasma/install.sh`؛ يتحقق السكربت من هوية الأداة ثم يكمل التثبيت أو يحدّث الحزمة المسجلة.
