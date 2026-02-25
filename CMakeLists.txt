cmake_minimum_required(VERSION 3.13)

# Initialize Pico SDK
include(pico_sdk_import.cmake OPTIONAL)

# Professional project name
project(PicoAirMouse C CXX ASM)
pico_sdk_init()

# Define the main executable and its source files
add_executable(air_mouse
    air_mouse.c
    usb_descriptors.c
)

# Tell the compiler where to find local header files (like tusb_config.h)
target_include_directories(air_mouse PRIVATE ${CMAKE_CURRENT_LIST_DIR})

# Link necessary hardware libraries and TinyUSB
target_link_libraries(air_mouse 
    pico_stdlib 
    hardware_i2c
    tinyusb_device
    tinyusb_board
)

# Disable standard IO over USB/UART since this is a pure HID device
pico_enable_stdio_usb(air_mouse 0)
pico_enable_stdio_uart(air_mouse 0)

# Generate the .uf2 file for drag-and-drop deployment
pico_add_extra_outputs(air_mouse)