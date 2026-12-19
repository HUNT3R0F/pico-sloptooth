cmake_minimum_required(VERSION 3.13)

if(NOT DEFINED PICO_BOARD)
    set(PICO_BOARD pico2_w CACHE STRING "Board type (pico_w or pico2_w)")
endif()

# -DPICOLINK_DEBUG_CDC=ON adds a USB serial port that streams a log
# (useful for diagnosing sleep/wake behaviour). Off by default.
option(PICOLINK_DEBUG_CDC "Add a CDC serial debug log port" OFF)

include(pico_sdk_import.cmake)

project(picolink_lite C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(picolink_lite
    src/main.c
    src/usb_descriptors.c
    src/bth_device_sco.c
    src/hci_bridge.c
    src/logbuf.c
)

target_include_directories(picolink_lite PRIVATE src)

target_compile_definitions(picolink_lite PRIVATE
    CYW43_ENABLE_BLUETOOTH=1
    CYW43_LWIP=0
)

if(PICOLINK_DEBUG_CDC)
    target_compile_definitions(picolink_lite PRIVATE PICOLINK_DEBUG_CDC=1)
    set(PL_NAME "SlopTooth Lite (debug)")
else()
    set(PL_NAME "SlopTooth Lite")
endif()

# pico_cyw43_arch_poll: radio driver without any network stack (no lwIP, no Wi-Fi
# features); it is pumped from the main loop exactly as before.
target_link_libraries(picolink_lite
    pico_stdlib
    pico_unique_id
    pico_cyw43_arch_poll
    tinyusb_device
    tinyusb_board
)

pico_set_program_name(picolink_lite "${PL_NAME}")
pico_set_program_version(picolink_lite "1.0.1")

pico_add_extra_outputs(picolink_lite)
