cmake_minimum_required(VERSION 3.13)

# Raspberry Pi Pico 2 W: RP2350A + CYW43 wireless module.
set(PICO_BOARD pico2_w CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(omron_meter C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(omron_meter
    src/main.cpp
    src/sys/sys_data.cpp
    src/config/config.cpp
    src/drivers/st7789.cpp
    src/drivers/adc_temp.cpp
    src/sensors/sensors.cpp
    src/omron/omron.cpp
    src/wind/wind_adc.cpp
    src/hmi/hmi.cpp
    src/key/key.cpp
    src/network/socket_client.cpp
)

target_include_directories(omron_meter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sys
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config
    ${CMAKE_CURRENT_SOURCE_DIR}/src/drivers
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sensors
    ${CMAKE_CURRENT_SOURCE_DIR}/src/omron
    ${CMAKE_CURRENT_SOURCE_DIR}/src/wind
    ${CMAKE_CURRENT_SOURCE_DIR}/src/hmi
    ${CMAKE_CURRENT_SOURCE_DIR}/src/key
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
)

target_link_libraries(omron_meter
    pico_stdlib
    hardware_spi
    hardware_adc
    hardware_uart
    pico_multicore
    pico_cyw43_arch_lwip_threadsafe_background
)

pico_enable_stdio_usb(omron_meter 1)
pico_enable_stdio_uart(omron_meter 0)

pico_add_extra_outputs(omron_meter)
