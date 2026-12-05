cmake_minimum_required(VERSION 3.16)

project(ZakaatCalculator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(ZakaatCalculator
    main.cpp
)

target_link_libraries(ZakaatCalculator PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(MSVC)
    target_compile_options(ZakaatCalculator PRIVATE /utf-8)
endif()
