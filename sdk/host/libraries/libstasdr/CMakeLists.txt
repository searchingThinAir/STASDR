# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
cmake_minimum_required(VERSION 3.10...3.27)
project(libstasdr C)


################################################################################
# Version information
################################################################################

set(VERSION_INFO_MAJOR  2)
set(VERSION_INFO_MINOR  6)
set(VERSION_INFO_PATCH  1)
set(LIBSTASDR_VERSION
  ${VERSION_INFO_MAJOR}.${VERSION_INFO_MINOR}.${VERSION_INFO_PATCH})


if(NOT DEFINED VERSION_INFO_EXTRA)
    set(VERSION_INFO_EXTRA "")
endif()
include(Version)

set(VERSION "${VERSION_INFO}")
set(LIBVER "${VERSION_INFO_BASE}")

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/src/version.h
    @ONLY
)

if(MSVC)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/stasdr.rc.in
        ${CMAKE_CURRENT_BINARY_DIR}/stasdr.rc
        @ONLY
    )
endif()

if (NOT CMAKE_INSTALL_LIBDIR)
include(GNUInstallDirs)
endif (NOT CMAKE_INSTALL_LIBDIR)

if (NOT CMAKE_INSTALL_DOCDIR)
include(GNUInstallDirs)
endif (NOT CMAKE_INSTALL_DOCDIR)

# Fall back to just "lib" if the item provided by GNUInstallDirs doesn't exist
# For example, on Ubuntu 13.10 with CMake 2.8.11.2,
# /usr/lib/${CMAKE_LIBRARY_ARCHITECTURE} doesn't exist.
if (NOT EXISTS "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}")
    message(STATUS "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR} does not exist. Defaulting libstasdr install location to ${CMAKE_INSTALL_PREFIX}/lib.")
    set(CMAKE_INSTALL_LIBDIR lib)
endif()


################################################################################
# Configuration options
################################################################################

option(ENABLE_LIBSTASDR_LOGGING "Enable log messages in libstasdr." ON)

option(ENABLE_LIBSTASDR_SYSLOG "Enable logging to syslog (Linux/OSX)" OFF)

option(BUILD_LIBSTASDR_DOCUMENTATION "Build libstasdr documentation. Requries Doxygen." ${BUILD_DOCUMENTATION})
if(NOT ${BUILD_DOCUMENTATION})
    set(BUILD_LIBSTASDR_DOCUMENTATION OFF)
endif()

option(BUILD_LIBSTASDR_DOC_EXAMPLES "Compile examples that are included in Doxygen documentation (mainly for QA purposes)." ${BUILD_LIBSTASDR_DOCUMENTATION})

option(ENABLE_LIBSTASDR_SYNC_LOG_VERBOSE
      "Enable log_verbose() calls in the sync interface's data path. Note that this may harm performance."
      OFF
)

option(ENABLE_LIBSTASDR_NIOS_ACCESS_LOG_VERBOSE
       "Enable log_verbose() calls on frequently-used functions in nios_access.c. Note that this may produce a lot of log output."
       OFF
)

option(ENABLE_LOCK_CHECKS
       "Enable checks for lock acquisition failures (e.g., deadlock)"
       OFF
)

option(ENABLE_USB_DEV_RESET_ON_OPEN
       "Perform a USB port reset when opening a device. This works around an issue on some Linux USB 3.0 setups that prevents a device from being opened after an application crash or unclean exit."
       ${STASDR_OS_LINUX}
)

option(ENABLE_RFIC_TIMING_CALIBRATION
       "Perform timing calibration on the RFIC digital interface during initialization. This is only implemented on AD936x-based hardware."
       OFF
)


##############################
# Backend Support
##############################

option(ENABLE_BACKEND_USB
    "Enable USB backends. Required when using the stasdr with a host machine."
    ON
)

option(ENABLE_BACKEND_LIBUSB
    "Enable libusb backend support."
    ${LIBUSB_FOUND}
)

option(ENABLE_BACKEND_CYAPI
    "Enable CYAPI backend support."
    ${CYAPI_FOUND}
)

option(ENABLE_BACKEND_DUMMY
    "Enable dummy backend support. This is only useful for some developers."
    OFF
)

# Ensure we've got at least one backend enabled
if(NOT ENABLE_BACKEND_LIBUSB
   AND NOT ENABLE_BACKEND_LINUX_DRIVER
   AND NOT ENABLE_BACKEND_CYAPI
   AND NOT ENABLE_BACKEND_DUMMY)
    message(FATAL_ERROR
            "Cannot enable any libstasdr backends due to missing library support. "
            "Consider installing libusb dev package (libusb-1.0-0-dev on Ubuntu). "
            "No libstasdr backends are enabled. "
            "Please enable one or more backends." )
endif()

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/backend_config.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/src/backend/backend_config.h
    @ONLY
)


################################################################################
# Additional compiler options
################################################################################

if(ENABLE_LIBSTASDR_LOGGING)
    add_definitions(-DLOGGING_ENABLED)
endif()

if(ENABLE_LIBSTASDR_SYSLOG)
    add_definitions(-DLOG_SYSLOG_ENABLED)
endif()

if(ENABLE_LOCK_CHECKS)
    add_definitions(-DENABLE_LOCK_CHECKS)
endif()

if(ENABLE_RFIC_TIMING_CALIBRATION)
    add_definitions(-DENABLE_AD9361_DIGITAL_INTERFACE_TIMING_VERIFICATION)
endif()

if(${CMAKE_C_COMPILER_ID} STREQUAL "GNU" OR
   ${CMAKE_C_COMPILER_ID} STREQUAL "Clang")

    # Doing this manually instead of via add_compiler_export_flags() since
    # the GenerateExportHeader module appears to break for C-only projects:
    #
    # http://www.cmake.org/pipermail/cmake-commits/2012-August/013142.html
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fvisibility=hidden")
endif()

# We define LIBSTASDR_SEARCH_PREFIX to specify where libstasdr should look
# for files, such as FPGA bitstreams to autoload.
#
# This defaults to the value of ${CMAKE_INSTALL_PREFIX}. However,
# users may wish to override when cross compiling.
if(LIBSTASDR_SEARCH_PREFIX_OVERRIDE)
    add_definitions(-DLIBSTASDR_SEARCH_PREFIX="${LIBSTASDR_SEARCH_PREFIX_OVERRIDE}")
else()
    add_definitions(-DLIBSTASDR_SEARCH_PREFIX="${CMAKE_INSTALL_PREFIX}")
endif()


################################################################################
# Include paths
################################################################################

set(LIBSTASDR_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${STASDR_HOST_COMMON_INCLUDE_DIRS}
    ${STASDR_FW_COMMON_INCLUDE_DIR}
    ${STASDR_FPGA_COMMON_INCLUDE_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma
    ${CMAKE_CURRENT_BINARY_DIR}/src
)


################################################################################
# Build dependencies
################################################################################

if(MSVC)
    set(LIBSTASDR_INCLUDES ${LIBSTASDR_INCLUDES} ${MSVC_C99_INCLUDES})

    set(HAVE_THREADS true)
else(MSVC)
    find_package(Threads REQUIRED)
    if(Threads_FOUND)
        set(HAVE_THREADS true)
    else()
        set(HAVE_THREADS false)
    endif()
endif(MSVC)

if(STASDR_OS_OSX)
    set(LIBSTASDR_INCLUDES ${LIBSTASDR_INCLUDES} /usr/include/malloc)
endif()

if (NOT HAVE_THREADS)
    message(FATAL_ERROR "pthreads not found. This is required to build libstasdr.")
endif()

if(NOT ENABLE_BACKEND_USB)
    set(ENABLE_BACKEND_LIBUSB OFF)
    set(ENABLE_BACKEND_LINUX_DRIVER OFF)
endif()

if(ENABLE_BACKEND_LIBUSB)
    if(NOT LIBUSB_FOUND)
        message(FATAL_ERROR "libusb-1.0 not found. This is required to use the libstasdr libusb backend. For binary releases, try setting LIBUSB_PATH.")
    else(NOT LIBUSB_FOUND)
        if(LIBUSB_VERSION)
            if(NOT LIBUSB_VERSION VERSION_LESS "1.0.10")
                add_definitions(-DHAVE_LIBUSB_GET_VERSION)
            endif()

            if(WIN32)
                # We require v1.0.19 because it provides Windows 8 USB 3.0
                # speed detection fixes, additional AMD/Intel USB 3.0 root
                # hub support, and some fixes to issues reported on v1.0.18
                # that yielded corrupted samples.
                if(${LIBUSB_VERSION} VERSION_LESS "1.0.19")
                    message(FATAL_ERROR "libusb v1.0.19 is required in Windows.\n"
                                        "Please update libusb or consider using the Cypress backend if this is not possible.\n"
                                        "Detected version: ${LIBUSB_VERSION}\n")
                endif()
            elseif(APPLE)
                # A number of important changes were included in libusb
                # v1.0.16 hrough v1.0.18, including SuperSpeed support, 64-bit support,
                # and various build and crash fixes.
                if(${LIBUSB_VERSION} VERSION_LESS "1.0.18")
                    message(FATAL_ERROR "libusb v1.0.18 is required in OS X. Please update libusb."
                                        "Detected version: ${LIBUSB_VERSION}\n")
                endif()
            elseif(UNIX)
                # A number of reported issues supposedly became resolved after
                # updating to >= 1.0.16.
                if(${LIBUSB_VERSION} VERSION_LESS "1.0.16")
                    message(WARNING "\nlibusb >= 1.0.16 is HIGHLY recommended. "
                                    "If you experience issues or poor performance, please try updating libusb.\n"
                                    "Detected version: ${LIBUSB_VERSION}")
                endif()
            else()
                message(WARNING "Unexpected system type. Please report this warning to developers.")
            endif()
        elseif(STASDR_OS_FREEBSD)
            message(STATUS "Using FreeBSD's built-in libusb implementation.")
        else()
            message(WARNING "Not checking libstasdr/libusb compatibility because LIBUSB_VERSION is not defined.")
        endif()
        set(LIBSTASDR_INCLUDES ${LIBSTASDR_INCLUDES} ${LIBUSB_INCLUDE_DIRS})
    endif(NOT LIBUSB_FOUND)
endif(ENABLE_BACKEND_LIBUSB)

if(ENABLE_BACKEND_CYAPI)
    find_package(CyAPI REQUIRED)
    set(LIBSTASDR_INCLUDES ${LIBSTASDR_INCLUDES} ${CYAPI_INCLUDE_DIRS})
endif(ENABLE_BACKEND_CYAPI)

if(ENABLE_LIBSTASDR_SYNC_LOG_VERBOSE AND ENABLE_LIBSTASDR_LOGGING)
    add_definitions(-DENABLE_LIBSTASDR_SYNC_LOG_VERBOSE)
endif()

if(ENABLE_LIBSTASDR_NIOS_ACCESS_LOG_VERBOSE AND ENABLE_LIBSTASDR_LOGGING)
    add_definitions(-DENABLE_LIBSTASDR_NIOS_ACCESS_LOG_VERBOSE)
endif()

if(ENABLE_USB_DEV_RESET_ON_OPEN)
    add_definitions(-DENABLE_USB_DEV_RESET_ON_OPEN=1)
endif()

if(BUILD_AD936X)
    set(LIBSTASDR_LIBS ${LIBSTASDR_LIBS} ad936x)
endif(BUILD_AD936X)

include_directories(${LIBSTASDR_INCLUDES})


################################################################################
# Configure source files
################################################################################
set(LIBSTASDR_SOURCE_STASDR2
        ${STASDR_FPGA_COMMON_SOURCE_DIR}/ad936x_helpers.c
        ${STASDR_FPGA_COMMON_SOURCE_DIR}/stasdr2_common.c
        src/board/stasdr2/stasdr2.c
        src/board/stasdr2/capabilities.c
        src/board/stasdr2/common.c
        src/board/stasdr2/compatibility.c
        src/board/stasdr2/rfic_fpga.c
        src/board/stasdr2/rfic_host.c
)

set(LIBSTASDR_SOURCE
        src/backend/backend.c
        src/driver/spi_flash.c
        src/driver/fx3_fw.c
        src/driver/fpga_trigger.c
        src/driver/si5338.c
        src/driver/ina219.c
        src/driver/dac161s055.c
        src/driver/smb_clock.c
        src/board/stasdr1/stasdr1.c
        src/board/stasdr1/capabilities.c
        src/board/stasdr1/compatibility.c
        src/board/stasdr1/calibration.c
        src/board/stasdr1/flash.c
        src/board/stasdr1/image.c
        src/board/board.c
        src/expansion/xb100.c
        src/expansion/xb200.c
        src/expansion/xb300.c
        src/streaming/async.c
        src/streaming/sync.c
        src/streaming/sync_worker.c
        src/init_fini.c
        src/helpers/timeout.c
        src/helpers/file.c
        src/helpers/version.c
        src/helpers/wallclock.c
        src/helpers/interleave.c
        src/helpers/configfile.c
        src/version.h
        ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/CpuArch.c
        ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/LzFind.c
        ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/LzFindOpt.c
        ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/LzmaEnc.c
        src/devinfo.c
        src/device_calibration.c
        src/stasdr.c
        ${STASDR_HOST_COMMON_SOURCE_DIR}/sha256.c
        ${STASDR_HOST_COMMON_SOURCE_DIR}/conversions.c
        ${STASDR_HOST_COMMON_SOURCE_DIR}/log.c
        ${STASDR_FPGA_COMMON_SOURCE_DIR}/lms.c
        ${STASDR_FPGA_COMMON_SOURCE_DIR}/band_select.c
        ${STASDR_HOST_COMMON_SOURCE_DIR}/parse.c
        ${STASDR_HOST_COMMON_SOURCE_DIR}/range.c
)

if(BUILD_AD936X)
    set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE} ${LIBSTASDR_SOURCE_STASDR2})
endif()

if (MSVC)
        set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE} ${CMAKE_CURRENT_BINARY_DIR}/stasdr.rc)
endif()

if(ENABLE_BACKEND_USB)
    # Useful when doing FX3, NIOS-II, or FPGA debugging
    if(LIBSTASDR_DISABLE_USB_TIMEOUTS)
        add_definitions("-DPERIPHERAL_TIMEOUT_MS=0")
        add_definitions("-DCTRL_TIMEOUT_MS=0")
        add_definitions("-DBULK_TIMEOUT_MS=0")
    endif()

    set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE}
        src/backend/usb/nios_access.c
        src/backend/usb/nios_legacy_access.c
        src/backend/usb/usb.c
    )
endif()

if(LIBUSB_FOUND AND ENABLE_BACKEND_LIBUSB)
    set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE} src/backend/usb/libusb.c)
endif()

if(ENABLE_BACKEND_CYAPI)
    if(CYAPI_FOUND)
        set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE} src/backend/usb/cyapi.c)
        # CyAPI is C++
        set_source_files_properties(src/backend/usb/cyapi.c PROPERTIES LANGUAGE CXX)
    else()
        message(FATAL_ERROR "CyAPI was not found or is not compatible with this system.")
    endif()
endif()

if(ENABLE_BACKEND_DUMMY)
    set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE} src/backend/dummy/dummy.c)
endif()

if(ENABLE_BACKEND_LINUX_DRIVER)
    set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE} src/backend/linux.c)
endif()

if(STASDR_OS_OSX)
    if (NOT HAVE_CLOCK_GETTIME)
        message(STATUS "Including clock_gettime.c shim for macOS")
        set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE}
            ${STASDR_HOST_COMMON_SOURCE_DIR}/osx/clock_gettime.c
        )
    endif()
endif()

if(MSVC)
    if (NOT HAVE_CLOCK_GETTIME)
        message(STATUS "Including clock_gettime.c shim for Windows")
        set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE}
            ${STASDR_HOST_COMMON_SOURCE_DIR}/windows/clock_gettime.c
        )
    endif()

    message(STATUS "Including setenv.c shim for Windows")
    set(LIBSTASDR_SOURCE ${LIBSTASDR_SOURCE}
        ${STASDR_HOST_COMMON_SOURCE_DIR}/windows/setenv.c
    )
endif()

if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.20)
    cmake_policy(SET CMP0115 NEW)
endif(CMAKE_VERSION VERSION_GREATER_EQUAL 3.20)

set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/CpuArch.c
    ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/LzFind.c
    ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/LzFindOpt.c
    ${CMAKE_CURRENT_LIST_DIR}/../../../thirdparty/lzma/LzmaEnc.c
    PROPERTIES COMPILE_DEFINITIONS Z7_ST
)

add_library(libstasdr_shared SHARED ${LIBSTASDR_SOURCE})


################################################################################
# Build configuration
################################################################################

if(NOT MSVC)
    set(LIBSTASDR_LIBS ${LIBSTASDR_LIBS} ${CMAKE_THREAD_LIBS_INIT})
endif(NOT MSVC)

if(ENABLE_BACKEND_LIBUSB)
    set(LIBSTASDR_LIBS ${LIBSTASDR_LIBS} ${LIBUSB_LIBRARIES})
endif()

if(ENABLE_BACKEND_CYAPI)
    set(LIBSTASDR_LIBS ${LIBSTASDR_LIBS} ${CYAPI_LIBRARIES})
endif(ENABLE_BACKEND_CYAPI)

target_link_libraries(libstasdr_shared ${LIBSTASDR_LIBS})

# Adjust our output name
set_target_properties(libstasdr_shared PROPERTIES OUTPUT_NAME stasdr)

# Set shared library version
set_target_properties(libstasdr_shared PROPERTIES SOVERSION ${VERSION_INFO_MAJOR})

include(Shortfile)
define_file_basename_for_sources(libstasdr_shared)


################################################################################
# Generate pkg-config file
################################################################################

add_subdirectory(include)
foreach(inc ${LIBSTASDR_INCLUDE_DIR})
    list(APPEND LIBSTASDR_PC_CFLAGS "-I${inc}")
endforeach()

foreach(lib ${LIBSTASDR_LIBRARY_DIRS})
    list(APPEND LIBSTASDR_PC_PRIV_LIBS "-L${lib}")
endforeach()

set(LIBSTASDR_PC_PREFIX ${CMAKE_INSTALL_PREFIX})
set(LIBSTASDR_PC_EXEC_PREFIX \${prefix})
set(LIBSTASDR_PC_LIBDIR \${exec_prefix}/${CMAKE_INSTALL_LIBDIR})
set(LIBSTASDR_PC_INCLUDEDIR \${prefix}/include)
set(LIBSTASDR_PC_VERSION ${VERSION})
set(LIBSTASDR_PC_LIBS "-lstasdr")

# Use space-delimiter in the .pc file, rather than CMake's semicolon separator
string(REPLACE ";" " " LIBSTASDR_PC_CFLAGS "${LIBSTASDR_PC_CFLAGS}")
string(REPLACE ";" " " LIBSTASDR_PC_LIBS "${LIBSTASDR_PC_LIBS}")

# Unset these to avoid hard-coded paths in a cross-environment
if(CMAKE_CROSSCOMPILING)
    unset(LIBSTASDR_PC_CFLAGS)
    unset(LIBSTASDR_PC_LIBS)
endif()

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/libstasdr.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/libstasdr.pc
    @ONLY
)

if(${CMAKE_SYSTEM_NAME} MATCHES "FreeBSD")
install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/libstasdr.pc
    DESTINATION ${CMAKE_INSTALL_PREFIX}/libdata/pkgconfig
)
else()
install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/libstasdr.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig/
)
endif(${CMAKE_SYSTEM_NAME} MATCHES "FreeBSD")


################################################################################
# Library installation information
################################################################################

install(TARGETS libstasdr_shared
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} # .so/.dylib
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} # .a/.lib
    RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR} # .dll
)

# ###############################################################################
# CMake Config Files
# ###############################################################################
configure_file(
    ${PROJECT_SOURCE_DIR}/cmake/libstasdrConfigVersion.cmake.in
    ${PROJECT_BINARY_DIR}/stasdrConfigVersion.cmake @ONLY)

configure_file(
    ${PROJECT_SOURCE_DIR}/cmake/libstasdrConfig.cmake.in
    ${PROJECT_BINARY_DIR}/stasdrConfig.cmake @ONLY)

set(cmake_files
    ${PROJECT_BINARY_DIR}/stasdrConfig.cmake
    ${PROJECT_BINARY_DIR}/stasdrConfigVersion.cmake)

if(UNIX)
    install(FILES ${cmake_files} DESTINATION share/cmake/stasdr)
elseif(WIN32)
    install(FILES ${cmake_files} DESTINATION cmake)
endif()

################################################################################
# Informational output
################################################################################

message(STATUS "libstasdr version: ${VERSION_INFO}")


################################################################################
# Doxygen documentation
################################################################################

if(BUILD_LIBSTASDR_DOC_EXAMPLES)
    add_subdirectory(doc/examples)
endif()

if(BUILD_LIBSTASDR_DOCUMENTATION)
    find_package(Doxygen)
    if(DOXYGEN_FOUND)
        message(STATUS "Configured to build libstasdr API documentation.")

        set(LOGO_IMAGE "${CMAKE_CURRENT_SOURCE_DIR}/doc/images/logo.png")

        file(GLOB INCLUDE_H ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h)
        file(GLOB DOC_DOX ${CMAKE_CURRENT_SOURCE_DIR}/doc/doxygen/*.dox)
        file(GLOB DOC_EXAMPLES ${CMAKE_CURRENT_SOURCE_DIR}/doc/examples/*)
        file(GLOB DOC_IMAGES ${CMAKE_CURRENT_SOURCE_DIR}/doc/images/*)
        set(DOXYGEN_SOURCE_FILES
            ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen/Doxyfile
            ${INCLUDE_H}
            ${DOC_DOX}
            ${CMAKE_CURRENT_SOURCE_DIR}/doc/doxygen/layout.xml
            ${DOC_EXAMPLES}
            ${DOC_IMAGES}
        )

        configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/doc/doxygen/Doxyfile.in
            ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen/Doxyfile
            @ONLY
        )

        add_custom_command(
            OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen/html/index.html
            DEPENDS ${DOXYGEN_SOURCE_FILES}
            COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen/Doxyfile
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen
            COMMENT "Generating libstasdr API documentation via Doxygen in: ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen"
        )

    add_custom_target(libstasdr-doxygen ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen/html/index.html)

    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/doc/doxygen/html/ DESTINATION ${CMAKE_INSTALL_DOCDIR}/html)

    else(DOXYGEN_FOUND)
        message(FATAL_ERROR "Could not find Doxygen. Unable to build libstasdr API documentation.")
    endif(DOXYGEN_FOUND)
endif(BUILD_LIBSTASDR_DOCUMENTATION)
