# Windows floating widget

The Windows app runs as a frameless, always-on-top desktop widget. Drag it by
the empty area in its header and use the close button to exit. The installer
adds Start Menu and desktop shortcuts.

## Supported Windows versions

The supported target is Windows 10 (version 1809 or later) and Windows 11.
This project requires Qt 6.5, which does not support Windows 7 or Windows 8.
Supporting those older systems would require a separate port to Qt 5.

## Build and create the installer

Install Qt 6.5 or later for the target architecture, CMake, a supported C++
compiler, and NSIS 3.03 or later. From a developer command prompt with Qt
available in `CMAKE_PREFIX_PATH`, run:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.8.0\msvc2022_64"
cmake --build build --config Release
cpack --config build\CPackConfig.cmake -G NSIS
```

The generated installer is named `Wird-<version>-win64.exe` (the architecture
suffix may vary by generator). The Qt deployment script collects the
application's runtime libraries and QML dependencies during installation.

Launch **Wird Widget** from the Start Menu or desktop shortcut. The widget
starts its background daemon automatically; reading progress and settings are
stored in the current Windows user profile.

