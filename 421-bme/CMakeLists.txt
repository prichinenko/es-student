cmake_minimum_required(VERSION 3.15)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)

add_compile_options(-Wall)

# set(PICO_SDK_PATH "/hdd/data3/microcontrollers/rp2040/mfti/module_1/pico-sdk")


# ── читаем firmware.h и вытаскиваем FIRMWARE_* ──────────────
# file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/firmware.h FIRMWARE_LINES
#      REGEX "^#define +FIRMWARE_[A-Z_]+ +\"")

# foreach(line IN LISTS FIRMWARE_LINES)
#     if(line MATCHES "FIRMWARE_([A-Z_]+) +\"([^\"]*)\"")
#         set("FW_${CMAKE_MATCH_1}" "${CMAKE_MATCH_2}")
#     endif()
# endforeach()

# sanity-check: если что-то не нашлось — падаем с внятной ошибкой
# foreach(name NAME VERSION PROJECT REPO)
#     if(NOT DEFINED FW_${name})
#         message(FATAL_ERROR "firmware.h: не найден FIRMWARE_${name}")
#     endif()
# endforeach()

set(PICO_BOARD pico_16m)
set(PICO_PLATFORM rp2040)
set(PICO_FLASH_SPI_CLKDIV 2)
set(PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/boards)

include(pico_sdk_import.cmake)

project(421_bme)
pico_sdk_init()

add_compile_definitions(PICO_STDIO_USB_STDOUT_TIMEOUT_US=10000)

add_subdirectory(../libs/stdio-text-protocol stdio-text-protocol)
add_subdirectory(../libs/bme280-driver bme280-driver)

add_library(platform STATIC platform/platform.c)
target_include_directories(platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(platform PRIVATE
    pico_stdlib
    hardware_i2c
)

add_library(logic STATIC
    logic/api/api.c
    logic/api/api-callbacks.c
)
target_include_directories(logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/logic)
target_link_libraries(logic
    PUBLIC stdio_text_protocol
    PRIVATE platform bme280_driver
)

add_executable(${PROJECT_NAME} main.c)

target_link_libraries(${PROJECT_NAME} PRIVATE logic platform pico_stdlib)

pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)
pico_add_extra_outputs(${PROJECT_NAME})