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

project(Motor_Control_test C CXX ASM)

# Add executable. Default name is the project name, version 0.1

add_executable(Motor_Control_test Motor_Control_test.c
    lib/bluepad32/src/main/main.c 
    my_platform.c
    motor_control.c
    ${BTSTACK_MISSING_SOURCES})

# PICO_BOARD should be set to 'pico_w', 'pico2_w' or not set at all.
if(DEFINED PICO_BOARD)
    message(DEBUG, "Using PICO_BOARD ${PICO_BOARD}")
else()
    message(VERBOSE, "PICO_BOARD not defined. Using 'pico_w'")
    set(PICO_BOARD "pico_w")
endif()

set(BLUEPAD32_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/lib/bluepad32)

# To use BTstack from Pico SDK do
set(BTSTACK_ROOT ${PICO_SDK_PATH}/lib/btstack)

# If you want to use latest BTstack (included in Bluepad32 repo),
# uncomment the following lines:
# -- uncomment from here:
#set(BTSTACK_ROOT ${BLUEPAD32_ROOT}/external/btstack)
#set(PICO_BTSTACK_PATH ${BTSTACK_ROOT})
# Add missing files here. See:
# https://github.com/bluekitchen/btstack/issues/649
# https://github.com/raspberrypi/pico-sdk/issues/2142
#set(BTSTACK_MISSING_SOURCES
#    ${BTSTACK_ROOT}/src/hci_event_builder.c
#)
# -- uncomment until here
# And you need to apply this patch in Pico SDK
# https://github.com/raspberrypi/pico-sdk/pull/2157

# initialize the SDK based on PICO_SDK_PATH
# note: this must happen before project()
include(pico_sdk_import.cmake)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# initialize the Raspberry Pi Pico SDK
pico_sdk_init()

pico_set_program_name(Motor_Control_test "Motor_Control_test")
pico_set_program_version(Motor_Control_test "0.1")
# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Motor_Control_test 0)
pico_enable_stdio_usb(Motor_Control_test 1)

# add_executable(${PROJECT_NAME}
#     lib/bluepad32/src/main/main.c
#     my_platform.c
#     ${BTSTACK_MISSING_SOURCES}
# )

add_library(bluepad32 STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/sdkconfig.h
    ${CMAKE_CURRENT_SOURCE_DIR}/btstack_config.h
    my_platform.c
    lib/bluepad32/src/components/bluepad32/uni_hid_device.c
    lib/bluepad32/src/components/bluepad32/uni_init.c
    lib/bluepad32/src/components/bluepad32/uni_joystick.c
    lib/bluepad32/src/components/bluepad32/uni_log.c
    lib/bluepad32/src/components/bluepad32/uni_property.c
    lib/bluepad32/src/components/bluepad32/uni_utils.c
    lib/bluepad32/src/components/bluepad32/uni_version.c
    lib/bluepad32/src/components/bluepad32/uni_virtual_device.c
    lib/bluepad32/src/components/bluepad32/arch/uni_system_pico.c
    lib/bluepad32/src/components/bluepad32/arch/uni_console_pico.c
    lib/bluepad32/src/components/bluepad32/arch/uni_log_pico.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_ds4.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_allowlist.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_bredr.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_conn.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_hci_cmd.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_le.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_sdp.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_service.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt_setup.c
    lib/bluepad32/src/components/bluepad32/bt/uni_bt.c
    lib/bluepad32/src/components/bluepad32/controller/uni_mouse.c
    lib/bluepad32/src/components/bluepad32/uni_circular_buffer.c
    
    lib/bluepad32/src/components/bluepad32/controller/uni_controller.c
    lib/bluepad32/src/components/bluepad32/controller/uni_balance_board.c
    lib/bluepad32/src/components/bluepad32/controller/uni_keyboard.c
    lib/bluepad32/src/components/bluepad32/controller/uni_gamepad.c
    lib/bluepad32/src/components/bluepad32/uni_property.c
    # lib/bluepad32/src/components/bluepad32/uni_property_static.c
    lib/bluepad32/src/components/bluepad32/uni_virtual_device.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_ds3.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_ds4.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_ds5.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_switch.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_xboxone.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_mouse.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_keyboard.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_generic.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_icade.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_ouya.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_nimbus.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_stadia.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_psmove.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_smarttvremote.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_8bitdo.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_atari.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_wii.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_steam.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_android.c
    # lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_hat.c
    # lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_utils.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_keyboard.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser_mouse.c
    lib/bluepad32/src/components/bluepad32/parser/uni_hid_parser.c
    # lib/bluepad32/src/components/bluepad32/uni_gamepad_mappings.c
    lib/bluepad32/src/components/bluepad32/platform/uni_platform.c
    lib/bluepad32/src/components/bluepad32/controller/uni_controller_type.c
    lib/bluepad32/src/components/bluepad32/arch/uni_property_pico.c
    #必要なソースファイルをすべてここに追加
)

target_include_directories(bluepad32 PUBLIC
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(Motor_Control_test PRIVATE
    Motor_Control_test
    lib/bluepad32/src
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
    ${BTSTACK_ROOT}/examples/pico_w/src
    Motor_Control_test)

# Needed when using BTstack from our branch
include_directories(${BTSTACK_ROOT}/3rd-party/bluedroid/encoder/include)
include_directories(${BTSTACK_ROOT}/3rd-party/bluedroid/decoder/include)
# Need for certain IDEs, like CLion. Otherwise it won't find btstack
include_directories(${BTSTACK_ROOT}/examples/pico_w/src)
include_directories(${PICO_SDK_PATH}/src/rp2_common/hardware_pwm/include)

target_link_libraries(Motor_Control_test PUBLIC
    pico_stdlib
    hardware_pwm
    pico_cyw43_arch_none
    pico_btstack_classic
    pico_btstack_cyw43
    bluepad32
)

add_subdirectory(${BLUEPAD32_ROOT}/src/components/bluepad32 libbluepad32)

pico_enable_stdio_usb(Motor_Control_test 1)
pico_enable_stdio_uart(Motor_Control_test 0)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(Motor_Control_test)
