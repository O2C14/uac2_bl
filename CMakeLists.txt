cmake_minimum_required(VERSION 3.15)

include(proj.conf)

find_package(bouffalo_sdk REQUIRED HINTS $ENV{BL_SDK_BASE})

set(USB_BASE ${CMAKE_CURRENT_SOURCE_DIR}/../../CherryUSB)

target_sources(app PRIVATE
uac2_app.c
i2c_ctrl.c
i2s_ctrl.c
${USB_BASE}/core/usbd_core.c
${USB_BASE}/port/bouffalolab/usb_dc_bl.c
${USB_BASE}/class/audio/usbd_audio.c
)

sdk_add_include_directories(.)

sdk_add_compile_definitions(-DCONFIG_USB_HS)
sdk_add_include_directories(${USB_BASE}/common)
sdk_add_include_directories(${USB_BASE}/core)
sdk_add_include_directories(${USB_BASE}/class/audio)
# sdk_add_compile_definitions(-DCONFIG_CHERRYDAP_USE_MSC)

sdk_set_main_file(main.c)

project(uac2)
