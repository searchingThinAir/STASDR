# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
# - Try to find LibSTASDR
# Once done this will define
#
#  LibSTASDR_FOUND - System has libstasdr
#  LibSTASDR_INCLUDE_DIRS - The libstasdr include directories
#  LibSTASDR_LIBRARIES - The libraries needed to use libstasdr
#  LibSTASDR_DEFINITIONS - Compiler switches required for using libstasdr
#  LibSTASDR_VERSION - The libstasdr version
#

find_package(PkgConfig)
pkg_check_modules(LibSTASDR_PKG libstasdr)
set(LibSTASDR_DEFINITIONS ${PC_LibSTASDR_CFLAGS_OTHER})

find_path(LibSTASDR_INCLUDE_DIR NAMES libstasdr.h
    HINTS ${LibSTASDR_PKG_INCLUDE_DIRS}
    PATHS
    /usr/include
    /usr/local/include )

find_library(LibSTASDR_LIBRARY NAMES stasdr
    HINTS ${LibSTASDR_PKG_LIBRARY_DIRS}
    PATHS
    /usr/lib
    /usr/local/lib )

set(LibSTASDR_VERSION ${PC_LibSTASDR_VERSION})

include(FindPackageHandleStandardArgs)
# handle the QUIETLY and REQUIRED arguments and set LibSTASDR_FOUND to TRUE
# if all listed variables are TRUE
# Note that `FOUND_VAR LibSTASDR_FOUND` is needed for cmake 3.2 and older.
find_package_handle_standard_args(LibSTASDR
                                  FOUND_VAR LibSTASDR_FOUND
                                  REQUIRED_VARS LibSTASDR_LIBRARY LibSTASDR_INCLUDE_DIR
                                  VERSION_VAR LibSTASDR_VERSION)

mark_as_advanced(LibSTASDR_LIBRARY LibSTASDR_INCLUDE_DIR LibSTASDR_VERSION)

set(LibSTASDR_LIBRARIES ${LibSTASDR_LIBRARY} )
set(LibSTASDR_INCLUDE_DIRS ${LibSTASDR_INCLUDE_DIR} )
