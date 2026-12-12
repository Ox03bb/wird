![Qt 6](https://img.shields.io/badge/-Qt%206-41CD52?style=flat&logo=qt&logoColor=white)
![QML](https://img.shields.io/badge/-QML-41CD52?style=flat&logo=qt&logoColor=white)
![C++](https://img.shields.io/badge/-C++-00599C?style=flat&logo=cplusplus&logoColor=white)

# وِرْد - نافذتك للقرآن

وِرْد هو نافدة سطح مكتب (Widget) يُبقي القرآن الكريم قريباً منك دائماً، ويذكّرك بالمحافظة على وردك اليومي، ولو بقراءة آية واحدة، مع مساعدتك على تنظيم قراءتك ومتابعة تقدّمك في الختمة، من خلال واجهة عربية بسيطة ومريحة للقراءة.

> **الحالة**: التطبيق في مرحلة التطوير، وسيتم إضافة المزيد من الميزات قريباً.

## الصفحات والميزات الرئيسية:

1. **صفحة السور:** عرض سور القرآن الكريم، مع معلومات كل سورة ونسبة التقدّم في قراءتها، وإمكانية البحث عن السور.
2. **صفحة الآيات:** عرض الآيات القرآنية مع التشكيل، والتنقل بين الآيات السابقة والتالية، وحفظ موضع القراءة.
3. **صفحة الإحصائيات:** متابعة الورد اليومي، وعدد أيام القراءة المتتالية، وتقدّم الختمة، ومتوسط القراءة والسور المكتملة.
4. **صفحة الإعدادات:** تخصيص المظهر والألوان، والتبديل بين الوضع الفاتح والليلي والتلقائي، والتحكم في حجم الخط وهدف الورد اليومي بالآيات أو الصفحات أو الأحزاب، وإدارة الحساب.

## بناء وتشغيل النسخة التجريبية

يتكوّن التطبيق من واجهة سطح المكتب `wird` وخدمة خلفية `wird-daemon`. يتواصل العميل والخدمة عبر مقبس محلي برسائل NDJSON؛ الخدمة وحدها تحفظ التقدم والإعدادات وترسل إشعارات النظام.

```sh
cmake -S . -B build -DWIRD_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/wird
```

### تكامل Quickshell

لخطوات البناء والتثبيت والإزالة وخيارات مجلد الإعدادات، راجع [دليل تكامل Quickshell](./integrations/quickshell/README.md).

### تكامل KDE Plasma 6

لبناء أداة Plasma وتثبيتها، راجع [دليل تكامل KDE Plasma](./integrations/plasma/README.md).

### أداة Windows العائمة

على Windows 10 وWindows 11، يمكن بناء مُثبّت الأداة العائمة عبر CMake وNSIS؛ راجع [دليل تكامل Windows](./integrations/windows/README.md). لا يدعم Qt 6 Windows 7 أو Windows 8.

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
