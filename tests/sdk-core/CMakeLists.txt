cmake_minimum_required(VERSION 3.19)
project(zui_core_package_check NONE)

find_package(ZUI CONFIG REQUIRED)
if(NOT TARGET ZUI::Core OR TARGET ZUI::SuiteTheme)
    message(FATAL_ERROR "A core-only request must expose ZUI::Core and omit ZUI::SuiteTheme")
endif()
