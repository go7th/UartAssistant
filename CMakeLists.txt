cmake_minimum_required(VERSION 3.16)

project(UartAssistant VERSION 0.1 LANGUAGES CXX)

if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets SerialPort)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        page/setting.h
        page/setting.cpp
        page/setting.ui
        page/index.h
        page/index.cpp
        page/index.ui
        resource.qrc
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(UartAssistant
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}

    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET UartAssistant APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(UartAssistant SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(UartAssistant
            ${PROJECT_SOURCES}
        )
    endif()
endif()

# JSON 配置直接使用 QtCore 的 QJsonDocument / QJsonObject，无需额外序列化模块。

target_link_libraries(UartAssistant PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::SerialPort
)

file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/setting.json" UART_ASSISTANT_CONFIG_FILE_PATH)
target_compile_definitions(UartAssistant PRIVATE
    "UART_ASSISTANT_CONFIG_FILE_PATH=\"${UART_ASSISTANT_CONFIG_FILE_PATH}\""
)

if(WIN32)
    configure_file(resources/app.rc.in ${CMAKE_CURRENT_BINARY_DIR}/app.rc @ONLY)
    target_sources(UartAssistant PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/app.rc)
endif()

if(APPLE)
    set_source_files_properties(resources/uart-assistant.icns
        PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    target_sources(UartAssistant PRIVATE resources/uart-assistant.icns)
    set_target_properties(UartAssistant PROPERTIES
        MACOSX_BUNDLE_ICON_FILE "uart-assistant.icns")
endif()

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.UartAssistant)
endif()
set_target_properties(UartAssistant PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS UartAssistant
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(UartAssistant)
endif()
