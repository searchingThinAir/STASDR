/* Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE. */
#include "host_config.h"

#include "board.h"

extern const struct board_fns stasdr1_board_fns;
extern const struct board_fns stasdr2_board_fns;

const struct board_fns *stasdr_boards[] = {
    &stasdr1_board_fns,
    &stasdr2_board_fns,
};

const unsigned int stasdr_boards_len = ARRAY_SIZE(stasdr_boards);
