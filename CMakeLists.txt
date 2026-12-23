cmake_minimum_required(VERSION 3.21)
project(Rental LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

if(MSVC)
    add_compile_options(/utf-8) # русские строки в исходниках
endif()

# Общая логика: всё из src/, кроме консольного main.cpp
file(GLOB CORE_SOURCES src/*.cpp)
list(FILTER CORE_SOURCES EXCLUDE REGEX "src/main\\.cpp$")
add_library(rental_core STATIC ${CORE_SOURCES})
target_include_directories(rental_core PUBLIC include include/exceptions)

# Оконная версия
add_executable(rental_gui
    gui/src/main.cpp
    gui/include/AppContext.h
    gui/include/Ui.h
    gui/include/Theme.h
    gui/include/HazardStripe.h gui/src/HazardStripe.cpp
    gui/include/AnalyticsPage.h gui/src/AnalyticsPage.cpp
    gui/include/Dialogs.h gui/src/Dialogs.cpp
    gui/include/MainWindow.h gui/src/MainWindow.cpp)
target_include_directories(rental_gui PRIVATE gui/include gui/include/exceptions)
target_link_libraries(rental_gui PRIVATE rental_core Qt6::Widgets)
if(WIN32)
    add_library(app_icon OBJECT resources/app.rc)
    target_link_libraries(rental_gui PRIVATE app_icon)
endif()
qt_add_resources(rental_gui "icons" PREFIX "/" FILES resources/app.png) # значок встраивается в программу
set_target_properties(rental_gui PROPERTIES WIN32_EXECUTABLE ON) # без чёрного окна консоли

# Консольная версия
add_executable(rental_console src/main.cpp)
target_link_libraries(rental_console PRIVATE rental_core)
