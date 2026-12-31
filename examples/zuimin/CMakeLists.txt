cmake_minimum_required(VERSION 3.19)
set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
project(zuimin C)

find_program(CMAKE_OBJCOPY NAMES objcopy REQUIRED)
zos_use(zvb)
find_package(ZVB_SDK REQUIRED)
zos_use(zui)
find_package(ZUI CONFIG REQUIRED)

add_executable(zuimin main.c)
target_link_libraries(zuimin PRIVATE zvb_gfx ZUI::Core)
zos_add_outputs(zuimin)
