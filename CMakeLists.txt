cmake_minimum_required(VERSION 3.21)
project(wird VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.5)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.8)
    qt_policy(SET QTP0004 NEW)
endif()

option(WIRD_BUILD_TESTS "Build unit tests" OFF)
option(WIRD_DEV_TOOLS "Build the developer screenshot tour (WIRD_SCREENSHOT_DIR)" OFF)

# Back-end (no QML dependency, so it is unit-testable)
add_library(wird_core STATIC
    src/quranmodel.cpp
    src/progressstore.cpp
    src/appsettings.cpp
    src/reminder.cpp
    src/quranunits.h
    includes/quranmodel.h
    includes/progressstore.h
    includes/appsettings.h
    includes/reminder.h
)
target_include_directories(wird_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/includes)
target_link_libraries(wird_core PUBLIC Qt6::Core)

qt_add_executable(wird src/main.cpp)
target_compile_definitions(wird PRIVATE WIRD_VERSION="${PROJECT_VERSION}")
if(WIRD_DEV_TOOLS)
    target_sources(wird PRIVATE tools/screenshot_tour.cpp)
    target_compile_definitions(wird PRIVATE WIRD_DEV_TOOLS)
endif()

set(WIRD_QML
    qml/Main.qml qml/Theme.qml qml/Format.qml
    qml/SurahsPage.qml qml/AyahPage.qml qml/StatsPage.qml qml/SettingsPage.qml
    qml/Txt.qml qml/Icon.qml qml/Ornament.qml qml/Meter.qml qml/Card.qml qml/FocusRing.qml
    qml/IconButton.qml qml/ActionButton.qml qml/ChoiceButton.qml qml/Stepper.qml
    qml/Field.qml qml/Scroll.qml qml/Toast.qml
)
set_source_files_properties(qml/Theme.qml qml/Format.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
# Flatten: every QML file lives at the module root (qrc:/qt/qml/Wird/<Name>.qml)
foreach(f IN LISTS WIRD_QML)
    get_filename_component(n ${f} NAME)
    set_source_files_properties(${f} PROPERTIES QT_RESOURCE_ALIAS ${n})
endforeach()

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
target_link_libraries(wird PRIVATE wird_core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)

install(TARGETS wird RUNTIME DESTINATION bin)

if(WIRD_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
