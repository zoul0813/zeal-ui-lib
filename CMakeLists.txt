cmake_minimum_required(VERSION 3.19)
set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
project(zeal_ui C)
option(ZUI_BUILD_SUITE_THEME "Build and install the optional suite theme" ON)
option(ZUI_BUILD_EXAMPLES "Build native examples" ON)
add_library(zeal_ui STATIC src/base.c src/hit.c src/fill.c src/text.c src/button.c src/dialog.c
    src/number.c src/cursor.c src/swatch.c src/field.c src/meter.c src/heading.c src/menu.c src/strip.c src/status.c)
target_include_directories(zeal_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
install(TARGETS zeal_ui ARCHIVE DESTINATION lib)
install(FILES include/zeal_ui.h DESTINATION include)
install(FILES cmake/zui_init.cmake cmake/zui-config.cmake DESTINATION cmake)
if(ZUI_BUILD_SUITE_THEME)
    add_library(zeal_ui_suite STATIC src/suite.c)
    target_include_directories(zeal_ui_suite PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    install(TARGETS zeal_ui_suite ARCHIVE DESTINATION lib)
    install(FILES include/zeal_ui_suite.h DESTINATION include)
endif()

# Dependency installers can build this target without staging a TF image.
add_custom_target(zui_sdk
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}" --prefix "${CMAKE_BINARY_DIR}/sdk"
    DEPENDS zeal_ui
    VERBATIM)
if(ZUI_BUILD_SUITE_THEME)
    add_dependencies(zui_sdk zeal_ui_suite)
endif()

if(ZUI_BUILD_EXAMPLES)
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
