cmake_minimum_required(VERSION 3.19)
# When embedded, use the consuming application's configured toolchain.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(ZOS_TOOLCHAIN sdcc)
    include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
    project(zeal_ui C)
endif()
add_library(zeal_ui STATIC src/base.c src/fill.c src/text.c)
target_include_directories(zeal_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
