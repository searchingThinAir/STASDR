# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
cmake_minimum_required(VERSION 3.10...3.27)

if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
    SET(SYSTEM_IS_LINUX TRUE)
    SET(UDEV_OPTION_DEFAULT ON)
else()
    SET(SYSTEM_IS_LINUX FALSE)
    SET(UDEV_OPTION_DEFAULT OFF)
endif()

option(INSTALL_UDEV_RULES
    "Install udev rules for the STA-SDR"
    ${UDEV_OPTION_DEFAULT}
)

set(UDEV_RULES_PATH
    "/etc/udev/rules.d"
    CACHE STRING
    "Target directory for udev rule installation. Ensure you have permissions to write to this directory."
)

set(STASDR_GROUP "plugdev" CACHE STRING "Group to associate stasdr devices with in udev rules")

set(STASDR_UDEV_FILES
    88-sta-sdr.rules
)

if(SYSTEM_IS_LINUX)
    if(INSTALL_UDEV_RULES)
        message(STATUS  "STA-SDR udev rules will be installed to '${UDEV_RULES_PATH}' upon running 'make install'")
        foreach(udevfile IN ITEMS ${STASDR_UDEV_FILES})
            configure_file(${CMAKE_CURRENT_SOURCE_DIR}/${udevfile}.in
                           ${CMAKE_CURRENT_BINARY_DIR}/${udevfile}
                           @ONLY
                          )

            install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${udevfile}
                    DESTINATION ${UDEV_RULES_PATH}
                    COMPONENT "udev_rules")
        endforeach(udevfile)
    else()
        message(STATUS
                "STA-SDR udev rules will not be installed because INSTALL_UDEV_RULES=OFF"
               )
    endif(INSTALL_UDEV_RULES)
else()
    if(INSTALL_UDEV_RULES)
        message(STATUS "udev rules not supported on this platform. Hide this message via -DINSTALL_UDEV_RULES=OFF")
    endif(INSTALL_UDEV_RULES)
endif()
