/*
 * sta-cli: terminal output (size, colour, cursor control) and single key presses.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#ifndef STA_CLI_TERM_H
#define STA_CLI_TERM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { KEY_NONE = -1, KEY_UP = 0x100, KEY_DOWN, KEY_LEFT, KEY_RIGHT };

struct term {
    bool tty;       /* stdout is a terminal */
    bool vt;        /* cursor movement works */
    bool color;     /* colour escape sequences */
    bool truecolor; /* 24-bit colour; otherwise 256 colours */
    bool utf8;      /* block and line-drawing characters */
    bool keys;      /* stdin is a terminal: read single key presses */
    int cols, rows;
};

/* Both stdin and stdout are terminals (someone is typing). */
bool term_interactive(void);

void term_init(struct term *t, bool ascii);
void term_update_size(struct term *t);
/* Raw keys and a hidden cursor; fullscreen also switches to the alternate screen. */
void term_enter(struct term *t, bool fullscreen);
void term_leave(struct term *t);
/* The next key press, or KEY_NONE. Never waits. */
int term_key(const struct term *t);

/* A frame is built in this buffer and written in one go, so the display does not flicker. */
struct sbuf {
    char *p;
    size_t len, cap;
};
void sb_putn(struct sbuf *b, const char *s, size_t n);
void sb_puts(struct sbuf *b, const char *s);
void sb_printf(struct sbuf *b, const char *fmt, ...);
void sb_spaces(struct sbuf *b, int n);
/* Write at most width characters of the UTF-8 string s (no escape sequences in s). */
void sb_fit(struct sbuf *b, const char *s, int width);
void sb_flush(struct sbuf *b, FILE *f);
void sb_free(struct sbuf *b);
/* Characters (not bytes) in a UTF-8 string. */
int u8len(const char *s);

struct rgb {
    unsigned char r, g, b;
};
/* Colour changes; they do nothing when colour is off. */
void sb_fg(struct sbuf *b, const struct term *t, struct rgb c);
void sb_bg(struct sbuf *b, const struct term *t, struct rgb c);
void sb_reset(struct sbuf *b, const struct term *t);

/* The STA logo: LOGO_ROWS lines of LOGO_COLS columns (logo.c). */
#define LOGO_COLS 25
#define LOGO_ROWS 30
void logo_line(struct sbuf *b, const struct term *t, int row);
/* 0..1 -> from the night background through STA olive to white. */
struct rgb palette(double x);

extern const struct rgb C_OLIVE, C_TEXT, C_DIM, C_MARK, C_WARN, C_BAD;

#endif
