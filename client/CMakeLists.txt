cmake_minimum_required(VERSION 3.21)
project(BatteryClient VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Svg)

qt_add_executable(battery_client
    src/main.cpp
    src/mainwindow.h src/mainwindow.cpp
    src/batterywidget.h src/batterywidget.cpp
    src/apiclient.h src/apiclient.cpp
    src/authdialog.h src/authdialog.cpp
    src/addstatedialog.h src/addstatedialog.cpp
    src/settingsdialog.h src/settingsdialog.cpp
    resources/app.qrc
)

target_link_libraries(battery_client PRIVATE Qt6::Widgets Qt6::Network Qt6::Svg)

if(WIN32)
    set_target_properties(battery_client PROPERTIES WIN32_EXECUTABLE ON)
endif()

install(TARGETS battery_client RUNTIME DESTINATION bin)