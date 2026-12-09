cmake_minimum_required(VERSION 3.16)
project(hmi_automotive_qt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Quick QuickControls2)
find_package(Qt6 6.2 QUIET COMPONENTS SerialPort)
find_package(Qt6 6.2 QUIET COMPONENTS Test)

if(COMMAND qt_standard_project_setup)
    qt_standard_project_setup()
endif()

set(HMI_COMMON_SOURCES
    src/CanClusterCodec.h
    src/CanClusterCodec.cpp
    src/S32K144CanBridge.h
    src/S32K144CanBridge.cpp
    src/S32K144SerialBridge.h
    src/S32K144SerialBridge.cpp
)

qt_add_executable(hmi_automotive_qt
    src/main.cpp
    ${HMI_COMMON_SOURCES}
    hmi-automotive.qrc
)

target_link_libraries(hmi_automotive_qt PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
)

if(Qt6SerialPort_FOUND)
    target_link_libraries(hmi_automotive_qt PRIVATE Qt6::SerialPort)
    target_compile_definitions(hmi_automotive_qt PRIVATE HMI_HAS_SERIALPORT=1)
endif()

if(Qt6Test_FOUND)
    enable_testing()
    add_executable(test_can_codec
        tests/test_can_codec.cpp
        ${HMI_COMMON_SOURCES}
        hmi-automotive.qrc
    )
    target_include_directories(test_can_codec PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(test_can_codec PRIVATE Qt6::Core Qt6::Quick Qt6::QuickControls2 Qt6::Test)
    if(Qt6SerialPort_FOUND)
        target_link_libraries(test_can_codec PRIVATE Qt6::SerialPort)
        target_compile_definitions(test_can_codec PRIVATE HMI_HAS_SERIALPORT=1)
    endif()
    add_test(NAME test_can_codec COMMAND test_can_codec)
endif()
