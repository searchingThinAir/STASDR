/*
 * The STA logo for the terminal: 16 x 40 pixels, two pixels per character cell (upper and
 * lower half blocks), so it takes 16 columns and 20 lines. Drawn by hand from the logo
 * artwork; the white line through the head is the gap from the forehead to the neck.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#include "term.h"

static const char *const logo_px[LOGO_ROWS * 2] = {
    ".........#......",
    ".......#.#.#....",
    ".....#######....",
    "...#########....",
    "..##########....",
    ".##########.#...",
    "#########..##...",
    "#######..#####..",
    "#####..########.",
    "#####.##########",
    "#####.#########.",
    "#####.#########.",
    "#####.########..",
    ".#####.#######..",
    "..#####.#####...",
    "...#####.####...",
    ".....###.###....",
    ".........###....",
    "........####....",
    ".......######...",
    ".......######...",
    "......#######...",
    "......########..",
    "......########..",
    "......########..",
    "......########..",
    ".....#########..",
    ".....#########..",
    ".....#########..",
    ".....#########..",
    "......########..",
    "................",
    "......#######...",
    ".......######...",
    ".......######...",
    ".......######...",
    ".......##.##....",
    ".......##.####..",
    ".......##.#####.",
    ".......####.....",
};

static const struct rgb LOGO_COLOR = { 0xa0, 0xa6, 0x5a }; /* the olive of the STA artwork */

void logo_line(struct sbuf *b, const struct term *t, int row)
{
    int x;
    if (row < 0 || row >= LOGO_ROWS) {
        sb_spaces(b, LOGO_COLS);
        return;
    }
    sb_fg(b, t, LOGO_COLOR);
    for (x = 0; x < LOGO_COLS; x++) {
        bool top = logo_px[2 * row][x] == '#', bottom = logo_px[2 * row + 1][x] == '#';
        if (t->utf8) {
            sb_puts(b, top && bottom ? "\xe2\x96\x88" /* █ */ : top ? "\xe2\x96\x80" /* ▀ */
                                     : bottom ? "\xe2\x96\x84" /* ▄ */ : " ");
        } else {
            sb_puts(b, top && bottom ? "#" : top ? "'" : bottom ? "." : " ");
        }
    }
    sb_reset(b, t);
}
