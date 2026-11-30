cmake_minimum_required(VERSION 3.21)
project(wird VERSION 0.1.0 LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Qml)
qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

qt_add_executable(wird
    src/main.cpp
    src/quranmodel.cpp
    includes/quranmodel.h
)

set_source_files_properties(src/main.qml PROPERTIES QT_RESOURCE_ALIAS main.qml)

qt_add_qml_module(wird
    URI Wird
    VERSION 1.0
    QML_FILES
        src/main.qml
    RESOURCES
        data/quran.xml
)

target_include_directories(wird PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/includes)
target_link_libraries(wird PRIVATE Qt6::Quick Qt6::Qml)
