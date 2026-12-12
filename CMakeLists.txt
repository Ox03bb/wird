cmake_minimum_required(VERSION 3.21)
project(wird VERSION 0.2.0 LANGUAGES CXX)

include(GNUInstallDirs)
set(WIRD_QML_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/qml")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_DAEMON "Build the Wird background daemon" ON)
option(BUILD_CLIENT "Build the shared WirdClient QML module" ON)
option(BUILD_APP "Build the standalone Wird desktop app" ON)
option(BUILD_PLASMA_WIDGET "Install the KDE Plasma 6 applet" OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(WIRD_WIDGET_DEFAULT ON)
else()
    set(WIRD_WIDGET_DEFAULT OFF)
endif()
option(BUILD_WIDGET "Install the Linux Quickshell entry point" ${WIRD_WIDGET_DEFAULT})
option(WIRD_BUILD_TESTS "Build unit tests" OFF)
option(WIRD_DEV_TOOLS "Build isolated developer tools such as the screenshot tour" OFF)

if(BUILD_WIDGET AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "BUILD_WIDGET is supported only on Linux")
endif()
if(BUILD_PLASMA_WIDGET AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "BUILD_PLASMA_WIDGET is supported only on Linux")
endif()
if(BUILD_PLASMA_WIDGET AND NOT BUILD_DAEMON)
    message(FATAL_ERROR "BUILD_PLASMA_WIDGET requires BUILD_DAEMON")
endif()
if((BUILD_APP OR BUILD_WIDGET OR BUILD_PLASMA_WIDGET) AND NOT BUILD_CLIENT)
    message(FATAL_ERROR "BUILD_APP, BUILD_WIDGET, and BUILD_PLASMA_WIDGET require BUILD_CLIENT")
endif()
if(WIRD_DEV_TOOLS AND (NOT BUILD_APP OR NOT BUILD_DAEMON OR NOT BUILD_CLIENT))
    message(FATAL_ERROR "WIRD_DEV_TOOLS requires BUILD_APP, BUILD_DAEMON, and BUILD_CLIENT")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core)
if(BUILD_DAEMON OR BUILD_CLIENT)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Network)
endif()
if(BUILD_APP OR BUILD_CLIENT OR BUILD_WIDGET OR BUILD_PLASMA_WIDGET)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Qml Quick QuickControls2)
endif()
qt_standard_project_setup(REQUIRES 6.5)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.8)
    qt_policy(SET QTP0004 NEW)
endif()

# Back-end (no QML dependency, so it is unit-testable)
add_library(wird_core STATIC
    core/src/quranmodel.cpp
    core/src/progressstore.cpp
    core/src/appsettings.cpp
    core/src/reminder.cpp
    core/include/wird/quranunits.h
    core/include/wird/quranmodel.h
    core/include/wird/progressstore.h
    core/include/wird/appsettings.h
    core/include/wird/reminder.h
)
target_include_directories(wird_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core/include)
target_link_libraries(wird_core PUBLIC Qt6::Core)

if(BUILD_CLIENT)
    qt_add_qml_module(wird_client SHARED
        URI WirdClient
        VERSION 1.0
        OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/WirdClient
        SOURCES
            client/src/ipc_client.h client/src/ipc_client.cpp
            client/src/backend_proxy.h client/src/backend_proxy.cpp
            client/src/wird_client.h client/src/wird_client.cpp
    )
    target_include_directories(wird_client PUBLIC client/src shared)
    target_link_libraries(wird_client PUBLIC Qt6::Core Qt6::Network Qt6::Qml)
    if(BUILD_DAEMON)
        target_compile_definitions(wird_client PRIVATE
            WIRD_DAEMON_DEV_PATH="$<TARGET_FILE:wird-daemon>"
            WIRD_DAEMON_INSTALL_PATH="${CMAKE_INSTALL_FULL_LIBEXECDIR}/wird/wird-daemon"
        )
    endif()
    install(TARGETS wird_client
        LIBRARY DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdClient
        RUNTIME DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdClient
    )
    if(TARGET wird_clientplugin)
        install(TARGETS wird_clientplugin
            LIBRARY DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdClient
            RUNTIME DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdClient
        )
    endif()
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/WirdClient/qmldir
        DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdClient
    )
endif()

set(WIRD_QML
   app/qml/Main.qml app/qml/WirdWidget.qml app/qml/Theme.qml app/qml/Format.qml
   app/qml/SurahsPage.qml app/qml/AyahPage.qml app/qml/StatsPage.qml app/qml/SettingsPage.qml
   app/qml/Txt.qml app/qml/Icon.qml app/qml/Ornament.qml app/qml/Meter.qml app/qml/Card.qml app/qml/FocusRing.qml
   app/qml/IconButton.qml app/qml/ActionButton.qml app/qml/ChoiceButton.qml app/qml/Stepper.qml
   app/qml/Field.qml app/qml/Scroll.qml app/qml/Toast.qml
)
set(WIRD_WIDGET_QML
   app/qml/WirdWidget.qml app/qml/Theme.qml app/qml/Format.qml
   app/qml/SurahsPage.qml app/qml/AyahPage.qml app/qml/StatsPage.qml app/qml/SettingsPage.qml
   app/qml/Txt.qml app/qml/Icon.qml app/qml/Ornament.qml app/qml/Meter.qml app/qml/Card.qml app/qml/FocusRing.qml
   app/qml/IconButton.qml app/qml/ActionButton.qml app/qml/ChoiceButton.qml app/qml/Stepper.qml
   app/qml/Field.qml app/qml/Scroll.qml app/qml/Toast.qml
)
set_source_files_properties(app/qml/Theme.qml app/qml/Format.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
foreach(f IN LISTS WIRD_QML)
   get_filename_component(n ${f} NAME)
   set_source_files_properties(${f} PROPERTIES QT_RESOURCE_ALIAS ${n})
endforeach()

if(BUILD_APP)
   qt_add_executable(wird app/src/main.cpp)
   target_compile_definitions(wird PRIVATE WIRD_VERSION="${PROJECT_VERSION}")
   if(WIRD_DEV_TOOLS)
      target_compile_definitions(wird PRIVATE WIRD_ENABLE_DEV_TOOLS)
   endif()
   qt_add_qml_module(wird
       URI Wird
       VERSION 1.0
       QML_FILES ${WIRD_QML}
       RESOURCES
           data/quran.xml
           fonts/Amiri-Regular.ttf
           fonts/Amiri-Bold.ttf
           fonts/AmiriQuran-Regular.ttf
           fonts/IBMPlexSansArabic-Regular.ttf
           fonts/IBMPlexSansArabic-SemiBold.ttf
           fonts/ReemKufi-Bold.ttf
   )
   target_link_libraries(wird PRIVATE wird_client Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
   install(TARGETS wird RUNTIME DESTINATION bin)
   if(WIN32)
      qt_generate_deploy_qml_app_script(TARGET wird OUTPUT_SCRIPT WIRD_DEPLOY_SCRIPT)
      install(SCRIPT ${WIRD_DEPLOY_SCRIPT})
   endif()
endif()

if(WIRD_DEV_TOOLS)
   add_executable(wird-screenshot-tour tools/screenshot_tour.cpp)
   target_link_libraries(wird-screenshot-tour PRIVATE Qt6::Core)
   target_compile_definitions(wird-screenshot-tour PRIVATE
       WIRD_APP_PATH="$<TARGET_FILE:wird>"
   )
   add_dependencies(wird-screenshot-tour wird)
endif()

if(BUILD_WIDGET OR BUILD_PLASMA_WIDGET)
   qt_add_qml_module(wird_ui SHARED
       URI WirdUI
       VERSION 1.0
       OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/WirdUI
       QML_FILES ${WIRD_WIDGET_QML}
       RESOURCES
           data/quran.xml
           fonts/Amiri-Regular.ttf
           fonts/Amiri-Bold.ttf
           fonts/AmiriQuran-Regular.ttf
           fonts/IBMPlexSansArabic-Regular.ttf
           fonts/IBMPlexSansArabic-SemiBold.ttf
           fonts/ReemKufi-Bold.ttf
   )
   target_link_libraries(wird_ui PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
   install(TARGETS wird_ui
       LIBRARY DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdUI
       RUNTIME DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdUI
   )
   if(TARGET wird_uiplugin)
       install(TARGETS wird_uiplugin
           LIBRARY DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdUI
           RUNTIME DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdUI
       )
   endif()
   install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/WirdUI/
       DESTINATION ${WIRD_QML_INSTALL_DIR}/WirdUI
       FILES_MATCHING PATTERN "*.qml" PATTERN "qmldir" PATTERN "*.xml" PATTERN "*.ttf"
   )
   if(BUILD_WIDGET)
      install(FILES widget/shell.qml DESTINATION share/wird/widget)
   endif()
endif()

if(BUILD_PLASMA_WIDGET)
   set(WIRD_PLASMA_INSTALL_DIR "${CMAKE_INSTALL_DATADIR}/plasma/plasmoids/org.wird.daily")
   install(FILES integrations/plasma/metadata.json
       DESTINATION ${WIRD_PLASMA_INSTALL_DIR}
   )
   install(DIRECTORY integrations/plasma/contents
       DESTINATION ${WIRD_PLASMA_INSTALL_DIR}
   )
endif()

if(BUILD_DAEMON)
   if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
       find_package(Qt6 6.5 COMPONENTS DBus QUIET)
   endif()
   qt_add_executable(wird-daemon
       daemon/src/main.cpp
       daemon/src/daemon_state.h daemon/src/daemon_state.cpp
       daemon/src/ipc_server.h daemon/src/ipc_server.cpp
       daemon/src/notifier.h daemon/src/notifier.cpp
       daemon/src/runtime_info.h daemon/src/runtime_info.cpp
   )
   target_include_directories(wird-daemon PRIVATE shared daemon/src)
   target_compile_definitions(wird-daemon PRIVATE
       WIRD_VERSION="${PROJECT_VERSION}"
       WIRD_QURAN_FILE="${CMAKE_CURRENT_SOURCE_DIR}/data/quran.xml"
   )
   target_link_libraries(wird-daemon PRIVATE wird_core Qt6::Core Qt6::Network)
   if(TARGET Qt6::DBus)
       target_link_libraries(wird-daemon PRIVATE Qt6::DBus)
       target_compile_definitions(wird-daemon PRIVATE WIRD_HAVE_DBUS)
   endif()
   qt_add_resources(wird-daemon wird_daemon_data
       PREFIX "/qt/qml/Wird"
       FILES data/quran.xml
   )
   if(WIN32)
      install(TARGETS wird-daemon RUNTIME DESTINATION bin)
   else()
      install(TARGETS wird-daemon RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/wird)
   endif()
endif()

if(WIRD_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(WIN32 AND BUILD_APP AND BUILD_DAEMON)
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_NAME "Wird")
    set(CPACK_PACKAGE_VENDOR "Wird")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "Wird")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A floating Quran reading widget")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    set(CPACK_NSIS_INSTALL_ROOT "$LOCALAPPDATA\\Programs")
    set(CPACK_NSIS_MENU_LINKS "bin/wird.exe" "Wird Widget")
    set(CPACK_NSIS_MUI_FINISHPAGE_RUN "bin/wird.exe")
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateShortCut \"$DESKTOP\\Wird Widget.lnk\" \"$INSTDIR\\bin\\wird.exe\"")
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete \"$DESKTOP\\Wird Widget.lnk\"")
    include(CPack)
endif()
