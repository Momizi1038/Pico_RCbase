cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(MiniRobo_Motor_Control C CXX ASM)

# Add executable. Default name is the project name, version 0.1

set(BLUEPAD32_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../pico/bluepad32)

add_executable(MiniRobo_Motor_Control Motor_Control_main.c
    # ${BLUEPAD32_ROOT}/src/main/main.c 
    my_platform.cpp
    motor_control.cpp
    ${BTSTACK_MISSING_SOURCES})

# PICO_BOARD should be set to 'pico_w', 'pico2_w' or not set at all.
if(DEFINED PICO_BOARD)
    message(DEBUG, "Using PICO_BOARD ${PICO_BOARD}")
else()
    message(VERBOSE, "PICO_BOARD not defined. Using 'pico_w'")
    set(PICO_BOARD "pico_w")
endif()

# Use the BTstack revision that accompanies Bluepad32.
set(BTSTACK_ROOT ${BLUEPAD32_ROOT}/external/btstack)
set(PICO_BTSTACK_PATH ${BTSTACK_ROOT})
if(EXISTS "${BTSTACK_ROOT}/src/hci_event_builder.c")
    set(BTSTACK_MISSING_SOURCES "${BTSTACK_ROOT}/src/hci_event_builder.c")
endif()
# The Pico SDK BTstack integration must support this BTstack revision.

# initialize the SDK based on PICO_SDK_PATH
# note: this must happen before project()
#  include(pico_sdk_import.cmake)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# initialize the Raspberry Pi Pico SDK
pico_sdk_init()

if(NOT EXISTS "${PICO_BTSTACK_PATH}/src/ble/gatt-service/hids_client.c"
   AND EXISTS "${PICO_BTSTACK_PATH}/src/ble/gatt-service/hids_host.c")
    get_target_property(BTSTACK_BLE_SOURCES pico_btstack_ble INTERFACE_SOURCES)
    list(REMOVE_ITEM BTSTACK_BLE_SOURCES
        "${PICO_BTSTACK_PATH}/src/ble/gatt-service/hids_client.c")
    list(APPEND BTSTACK_BLE_SOURCES
        "${PICO_BTSTACK_PATH}/src/ble/gatt-service/hids_host.c")
    set_property(TARGET pico_btstack_ble PROPERTY INTERFACE_SOURCES
        "${BTSTACK_BLE_SOURCES}")
endif()

pico_set_program_name(MiniRobo_Motor_Control "MiniRobo_Motor_Control")
pico_set_program_version(MiniRobo_Motor_Control "0.1")
# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(MiniRobo_Motor_Control 0)
pico_enable_stdio_usb(MiniRobo_Motor_Control 1)

# add_executable(${PROJECT_NAME}
#     ${BLUEPAD32_ROOT}/src/main/main.c
#     my_platform.c
#     ${BTSTACK_MISSING_SOURCES}
# )

# Use Bluepad32's target so it selects the platform-specific sources and headers.
add_subdirectory("${BLUEPAD32_ROOT}/src/components/bluepad32" libbluepad32)
target_include_directories(bluepad32 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_include_directories(MiniRobo_Motor_Control PRIVATE
    MiniRobo_Motor_Control
    ${BLUEPAD32_ROOT}/src
    ${BLUEPAD32_ROOT}/examples/pico_w/src
    ${BLUEPAD32_ROOT}/src/components/bluepad32/include
)
# Useful for debugging
#target_compile_definitions(${PROJECT_NAME} PRIVATE
#        PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=3000
#        WANT_HCI_DUMP=1 # This enables btstack debug
#        ENABLE_SEGGER_RTT=1
#)

# Needed for btstack_config.h / sdkconfig.h
# so that libbluepad32 can include them
include_directories(${BTSTACK_ROOT}/src
    ${BLUEPAD32_ROOT}/examples/pico_w/src
    MiniRobo_Motor_Control)

# Needed when using BTstack from our branch
include_directories(${BTSTACK_ROOT}/3rd-party/bluedroid/encoder/include)
include_directories(${BTSTACK_ROOT}/3rd-party/bluedroid/decoder/include)
# Need for certain IDEs, like CLion. Otherwise it won't find btstack
include_directories(${PICO_SDK_PATH}/src/rp2_common/hardware_pwm/include)

target_link_libraries(MiniRobo_Motor_Control PUBLIC
    pico_stdlib
    hardware_pwm
    pico_cyw43_arch_none
    pico_btstack_classic
    pico_btstack_cyw43
    bluepad32
)

pico_enable_stdio_usb(MiniRobo_Motor_Control 1)
pico_enable_stdio_uart(MiniRobo_Motor_Control 0)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(MiniRobo_Motor_Control)
