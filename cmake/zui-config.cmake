# Use the Zeal OS SDCC platform's imported-library encoding, not bare archives.
get_filename_component(_zui_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(ZUI_FOUND FALSE)
if(NOT EXISTS "${_zui_root}/include/zeal_ui.h" OR
   NOT EXISTS "${_zui_root}/lib/zeal_ui.lib")
    set(ZUI_NOT_FOUND_MESSAGE "Incomplete ZUI SDK: expected the core archive and header under ${_zui_root}")
    return()
endif()

function(_zui_import target library)
    if(NOT TARGET "${target}")
        add_library("${target}" INTERFACE IMPORTED)
        set_target_properties("${target}" PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${_zui_root}/include"
            IMPORTED_LIBNAME "${library}"
            INTERFACE_LINK_DIRECTORIES "${_zui_root}/lib"
            INTERFACE_LINK_DEPENDS "${_zui_root}/lib/${library}.lib")
    endif()
endfunction()

set(ZUI_SuiteTheme_FOUND FALSE)
set(ZUI_Dropdown_FOUND TRUE)
set(ZUI_Forms_FOUND FALSE)
if(EXISTS "${_zui_root}/include/zeal_ui_form.h")
    set(ZUI_Forms_FOUND TRUE)
endif()
foreach(_zui_component IN LISTS ZUI_FIND_COMPONENTS)
    if(_zui_component STREQUAL "Dropdown" OR (_zui_component STREQUAL "Forms" AND ZUI_Forms_FOUND))
        continue()
    elseif(_zui_component STREQUAL "SuiteTheme" AND
       EXISTS "${_zui_root}/include/zeal_ui_suite.h" AND
       EXISTS "${_zui_root}/lib/zeal_ui_suite.lib")
        set(ZUI_SuiteTheme_FOUND TRUE)
    elseif(ZUI_FIND_REQUIRED_${_zui_component})
        set(ZUI_NOT_FOUND_MESSAGE "ZUI component '${_zui_component}' is not installed or not supported")
        return()
    endif()
endforeach()
_zui_import(ZUI::Core zeal_ui)
if(ZUI_SuiteTheme_FOUND AND NOT TARGET ZUI::SuiteTheme)
    _zui_import(ZUI::SuiteTheme zeal_ui_suite)
    set_property(TARGET ZUI::SuiteTheme APPEND PROPERTY INTERFACE_LINK_LIBRARIES ZUI::Core)
endif()
set(ZUI_FOUND TRUE)
unset(_zui_root)
unset(_zui_component)
