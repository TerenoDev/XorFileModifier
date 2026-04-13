cmake_minimum_required(VERSION 3.16)
project(XorFileModifier VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    filemodifierworker.cpp
    filemodifierworker.h
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_standard_project_setup()
    qt_add_executable(XorFileModifier
        ${PROJECT_SOURCES}
    )
else()
    add_executable(XorFileModifier
        ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(XorFileModifier PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if (WIN32 AND MINGW)
    target_compile_definitions(XorFileModifier PRIVATE -D_FILE_OFFSET_BITS=64)
endif()

if(WIN32)
    set_target_properties(XorFileModifier PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()