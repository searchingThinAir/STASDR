# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
cmake_minimum_required(VERSION 3.10...3.27)

################################################################################
# Install libstasdr header files
################################################################################
install(FILES
        libstasdr.h
        libstasdr_legacy.h
        libstasdr_board.h
        DESTINATION include
       )

