# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
cmake_minimum_required(VERSION 3.10...3.27)
add_subdirectory(libstasdr)

# Conditionally add the test directory
option(TEST_LIBSTASDR "Enables libstasdr test output" OFF)
if(TEST_LIBSTASDR)
    message(STATUS "libstasdr_test: enabled")
    add_subdirectory(libstasdr_test)
else()
    message(STATUS "libstasdr_test: disabled")
endif()
