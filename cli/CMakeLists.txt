# sta-cli: STA's own command-line tool, built against libstasdr.
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
cmake_minimum_required(VERSION 3.16)
project(sta-cli C)

set(STA_SDK_VERSION "dev" CACHE STRING "SDK version shown by sta-cli")
set(STASDR_INCLUDE_DIR "" CACHE PATH "Directory with libstasdr.h (default: pkg-config)")
set(STASDR_LIBRARY "" CACHE FILEPATH "libstasdr library file (default: pkg-config)")

add_executable(sta-cli sta-cli.c live.c menu.c term.c dsp.c update.c logo.c)
if(STASDR_INCLUDE_DIR AND STASDR_LIBRARY)
    target_include_directories(sta-cli PRIVATE ${STASDR_INCLUDE_DIR})
    target_link_libraries(sta-cli PRIVATE ${STASDR_LIBRARY})
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(STASDR REQUIRED IMPORTED_TARGET libstasdr)
    target_link_libraries(sta-cli PRIVATE PkgConfig::STASDR)
endif()
target_compile_features(sta-cli PRIVATE c_std_99)
target_compile_definitions(sta-cli PRIVATE STA_SDK_VERSION="${STA_SDK_VERSION}" _POSIX_C_SOURCE=200809L)
if(MSVC)
    target_compile_definitions(sta-cli PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(sta-cli PRIVATE /utf-8)  # the source has UTF-8 block and line characters
else()
    target_compile_options(sta-cli PRIVATE -Wall -Wextra)
    target_link_libraries(sta-cli PRIVATE m)
endif()
include(GNUInstallDirs)
# Find libstasdr in the install prefix, unless that is a system library directory.
list(FIND CMAKE_PLATFORM_IMPLICIT_LINK_DIRECTORIES "${CMAKE_INSTALL_FULL_LIBDIR}" STA_SYSTEM_LIBDIR)
if(STA_SYSTEM_LIBDIR EQUAL -1)
    set_target_properties(sta-cli PROPERTIES INSTALL_RPATH "${CMAKE_INSTALL_FULL_LIBDIR}")
endif()
install(TARGETS sta-cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
