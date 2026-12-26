cmake_minimum_required(VERSION 3.19)
# When embedded, use the consuming application's configured toolchain.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(ZOS_TOOLCHAIN sdcc)
    include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
    project(zeal_ui C)
endif()
add_library(zeal_ui STATIC src/base.c src/hit.c src/fill.c src/text.c src/button.c src/dialog.c
    src/number.c src/cursor.c src/swatch.c src/field.c src/meter.c src/heading.c src/menu.c src/strip.c src/status.c)
target_include_directories(zeal_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
add_library(zeal_ui_suite STATIC src/suite.c)
target_include_directories(zeal_ui_suite PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Standalone native preview; not included by embedding projects.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    find_program(CMAKE_OBJCOPY NAMES objcopy REQUIRED)
    zos_use(zvb)
    find_package(ZVB_SDK REQUIRED)
    foreach(app IN ITEMS zuidemo zuimin)
        add_executable(${app} preview/main.c)
        add_dependencies(${app} zeal_ui)
        target_include_directories(${app} PRIVATE include)
        # sdldz80 interprets a bare archive before the IHX as the output name.
        target_link_libraries(${app} PRIVATE zvb_gfx "-k ${CMAKE_CURRENT_BINARY_DIR}" "-l zeal_ui.lib")
        set_property(TARGET ${app} APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/zeal_ui.lib")
        zos_add_outputs(${app})
    endforeach()
    target_compile_definitions(zuimin PRIVATE ZUI_MINIMAL=1)
endif()
