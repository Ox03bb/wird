![Qt 6](https://img.shields.io/badge/-Qt%206-41CD52?style=flat&logo=qt&logoColor=white)
![QML](https://img.shields.io/badge/-QML-41CD52?style=flat&logo=qt&logoColor=white)
![C++](https://img.shields.io/badge/-C++-00599C?style=flat&logo=cplusplus&logoColor=white)

# وِرْد - نافذة القرآن

وِرْد هو نافدة سطح مكتب (Widget) يُبقي القرآن الكريم قريباً منك دائماً، ويذكّرك بالمحافظة على وردك اليومي، ولو بقراءة آية واحدة، مع مساعدتك على تنظيم قراءتك ومتابعة تقدّمك في الختمة، من خلال واجهة عربية بسيطة ومريحة للقراءة.

> **الحالة**: التطبيق في مرحلة التطوير، وسيتم إضافة المزيد من الميزات قريباً.

## الصفحات والميزات الرئيسية:

1. **صفحة السور:** عرض سور القرآن الكريم، مع معلومات كل سورة ونسبة التقدّم في قراءتها، وإمكانية البحث عن السور.
2. **صفحة الآيات:** عرض الآيات القرآنية مع التشكيل، والتنقل بين الآيات السابقة والتالية، وحفظ موضع القراءة.
3. **صفحة الإحصائيات:** متابعة الورد اليومي، وعدد أيام القراءة المتتالية، وتقدّم الختمة، ومتوسط القراءة والسور المكتملة.
4. **صفحة الإعدادات:** تخصيص المظهر والألوان، والتبديل بين الوضع الفاتح والليلي والتلقائي، والتحكم في حجم الخط وهدف الورد اليومي بالآيات أو الصفحات أو الأحزاب، وإدارة الحساب.

## بناء وتشغيل النسخة التجريبية

يتكوّن التطبيق من خدمة `wird-daemon` وواجهة سطح المكتب `wird`، وتشترك واجهة Quickshell الاختيارية مع التطبيق في وحدة العميل وواجهة `WirdWidget.qml`. يتواصل العميل والخدمة عبر مقبس محلي برسائل NDJSON؛ الخدمة وحدها تحفظ التقدم والإعدادات وترسل إشعارات النظام.

```sh
cmake -S . -B build -DWIRD_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/wird
```

يبدأ التطبيق الخدمة عند الحاجة، وتظل الخدمة عاملة بعد إغلاق الواجهة. لا يوجد تشغيل تلقائي عند تسجيل الدخول في هذه النسخة. لتجربة أداة Quickshell من مجلد البناء:

```sh
QML_IMPORT_PATH="$PWD/build" quickshell --path "$PWD/widget/shell.qml"
```

### Make targets

يمكن استخدام `Makefile` لتجميع التطبيق والخدمة والعميل ووحدة Quickshell واختبارها وتثبيتها. التثبيت محلي للمستخدم، والمسار الافتراضي هو `~/opt/wird`:

```sh
make build
make test
make install
make run
make widget-install
make widget
make uninstall
```

`make widget` يضبط `QML_IMPORT_PATH` ومسار `wird-daemon` ثم يشغّل Quickshell؛ لذلك يلزم وجود `quickshell` في `PATH`. يمكن تغيير مسار التثبيت أو مجلد البناء أو برنامج Quickshell مثلاً عبر `make install PREFIX="$HOME/.local/opt/wird"` أو `make widget QUICKSHELL=/path/to/quickshell`. يقوم `make install` بالتجميع أولاً، بينما يزيل `make uninstall` الملفات المسجلة في CMake ضمن `PREFIX` فقط؛ ولا يحذف التقدم أو الإعدادات الموجودة خارج مجلد التثبيت. استخدم `make help` لعرض الأهداف والمتغيرات.

يستخدم IPC مقبساً محلياً بصيغة NDJSON، ولا يفتح منفذ TCP. يبدأ اتصال العميل برسالة `hello` موثقة برمز مؤقت، ثم يجلب لقطة الحالة؛ ويعيد جلبها عند انقطاع الاتصال أو فقدان رقم مراجعة. النص القرآني يُطلب عند الحاجة، ولا يدخل في لقطة الحالة. لا تشغّل إصداراً قديماً من التطبيق والخدمة معاً على ملف البيانات نفسه.

يمكن تحديد ملف خدمة مخصص عبر `WIRD_DAEMON_PATH`، أو عزل بيانات التجربة عبر `WIRD_DATA_DIR`. عند التثبيت، يضع CMake التطبيق في `bin/` والخدمة في `libexec/wird/` (وفي `bin/` على Windows)، ووحدتي QML في `lib/qt6/qml/WirdClient` و`WirdUI`، وأداة Quickshell في `share/wird/widget/shell.qml`. لتشغيل الأداة المثبتة، أضف مسار QML إلى `QML_IMPORT_PATH` عند الحاجة.

الإشعارات على Linux تستخدم خدمة `org.freedesktop.Notifications` عبر QtDBus، ثم تحاول `notify-send` عند تعذرها؛ غياب الاثنين يسجل خطأ ولا يدّعي نجاح الإشعار. يحتاج macOS إلى حزمة تطبيق وهوية إشعار مناسبة؛ ويحتاج Windows إلى `WIRD_APP_USER_MODEL_ID` مسجل وPowerShell لدعم مسار الإشعار الحالي. لم يُتحقق من بناء macOS/Windows أو ACL للأنبوب المحلي أو الإشعارات الأصلية على هذين النظامين في بيئة Linux الحالية. لا يوجد تشغيل تلقائي عند الدخول؛ تعمل التذكيرات ما دامت الخدمة تعمل.

أداة لقطات الشاشة للمطورين فقط، ولا تُبنى افتراضياً. تنشئ ملف بيانات مؤقتاً معزولاً، وتوقف خدمته قبل تنظيف الملف؛ لا تستخدم ملف المستخدم:

```sh
cmake -S . -B build-dev -DWIRD_DEV_TOOLS=ON -DWIRD_BUILD_TESTS=ON
cmake --build build-dev --target wird-screenshot-tour
QT_QPA_PLATFORM=offscreen ./build-dev/wird-screenshot-tour /tmp/wird-screenshots
```

## صور التطبيق:

بعدة مضاهر و ألوان مختلفة، مع إمكانية التبديل بين الوضع الفاتح والليلي والتلقائي
<table>
  <tr>
    <td align="center" width="24%">
      <strong>الإحصائيات</strong><br>
      <img src="design/assets/3.png" alt="صفحة الإحصائيات" width="320">
    </td>
    <td align="center" width="24%">
      <strong>الآيات</strong><br>
      <img src="design/assets/1.png" alt="صفحة الآيات" width="320">
    </td>
    <td align="center" width="24%">
      <strong>السور</strong><br>
      <img src="design/assets/2.png" alt="صفحة السور" width="320">
    </td>
    <td align="center" width="24%">
      <strong>الإعدادات</strong><br>
      <img src="design/assets/4.png" alt="صفحة الإعدادات" width="320">
    </td>
  </tr>
</table>
