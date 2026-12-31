cmake_minimum_required(VERSION 3.19)
set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
project(zuidemo C)

find_program(CMAKE_OBJCOPY NAMES objcopy REQUIRED)
zos_use(zvb)
find_package(ZVB_SDK REQUIRED)
zos_use(zui)
find_package(ZUI CONFIG REQUIRED COMPONENTS SuiteTheme Forms)

add_executable(zuidemo main.c)
target_link_libraries(zuidemo PRIVATE zvb_gfx ZUI::Core ZUI::SuiteTheme)
zos_add_outputs(zuidemo)
