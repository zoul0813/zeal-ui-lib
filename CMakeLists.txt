cmake_minimum_required(VERSION 3.19)
set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
project(zeal_ui C)
option(ZUI_BUILD_SUITE_THEME "Build and install the optional suite theme" ON)
add_library(zeal_ui STATIC src/base.c src/hit.c src/fill.c src/text.c src/font5x7.c src/button.c src/dialog.c
    src/number.c src/cursor.c src/swatch.c src/field.c src/meter.c src/heading.c src/menu.c
    src/dropdown.c src/dropdown_pointer.c src/mouse.c src/strip.c src/status.c src/form.c src/text_form.c)
set_source_files_properties(src/dropdown.c src/dropdown_pointer.c src/mouse.c src/text_form.c
    PROPERTIES COMPILE_OPTIONS "--opt-code-size")
target_include_directories(zeal_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
install(TARGETS zeal_ui ARCHIVE DESTINATION lib)
install(FILES include/zeal_ui.h include/zeal_ui_mouse.h include/zeal_ui_form.h DESTINATION include)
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
