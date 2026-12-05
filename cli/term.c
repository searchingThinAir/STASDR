/*
 * sta-cli: terminal output (size, colour, cursor control) and single key presses.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#include "term.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <conio.h>
#include <io.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

const struct rgb C_OLIVE = { 180, 188, 140 };
const struct rgb C_TEXT  = { 238, 240, 232 };
const struct rgb C_DIM   = { 128, 132, 120 };
const struct rgb C_MARK  = { 255, 255, 255 };
const struct rgb C_WARN  = { 232, 190, 90 };
const struct rgb C_BAD   = { 235, 100, 80 };

/* What term_enter changed, so it can be undone at exit even after an error. */
static struct {
    bool raw, cursor_hidden, alt_screen, registered;
#ifdef _WIN32
    UINT old_cp;
    bool cp_set;
#else
    struct termios saved;
#endif
} g_term;

static void restore(void)
{
    if (g_term.alt_screen) {
        fputs("\x1b[r\x1b[?1049l", stdout);
        g_term.alt_screen = false;
    }
    if (g_term.cursor_hidden) {
        fputs("\x1b[0m\x1b[?25h", stdout);
        g_term.cursor_hidden = false;
    }
    fflush(stdout);
#ifdef _WIN32
    g_term.raw = false;
#else
    if (g_term.raw) {
        tcsetattr(STDIN_FILENO, TCSANOW, &g_term.saved);
        g_term.raw = false;
    }
#endif
}

static void restore_at_exit(void)
{
    restore();
#ifdef _WIN32
    if (g_term.cp_set) {
        SetConsoleOutputCP(g_term.old_cp);
        g_term.cp_set = false;
    }
#endif
}

bool term_interactive(void)
{
#ifdef _WIN32
    return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

static bool env_has(const char *name, const char *what)
{
    const char *v = getenv(name);
    size_t i, n = strlen(what);
    if (v == NULL) {
        return false;
    }
    for (; *v; v++) {
        for (i = 0; i < n; i++) {
            char a = v[i], b = what[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (a != b) break;
        }
        if (i == n) {
            return true;
        }
    }
    return false;
}

void term_init(struct term *t, bool ascii)
{
    memset(t, 0, sizeof(*t));
    if (!g_term.registered) {
        atexit(restore_at_exit);
        g_term.registered = true;
    }
#ifdef _WIN32
    t->tty = _isatty(_fileno(stdout)) != 0;
    t->keys = _isatty(_fileno(stdin)) != 0;
    if (t->tty) {
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(out, &mode)) {
            t->vt = SetConsoleMode(out, mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
        }
        if (!g_term.cp_set) {
            g_term.old_cp = GetConsoleOutputCP();
            g_term.cp_set = SetConsoleOutputCP(CP_UTF8) != 0;
        }
        t->utf8 = g_term.cp_set;
        t->truecolor = true;
    }
#else
    t->tty = isatty(STDOUT_FILENO) != 0;
    t->keys = isatty(STDIN_FILENO) != 0;
    t->vt = t->tty && !env_has("TERM", "dumb");
    {
        /* The first of LC_ALL, LC_CTYPE, LANG that is set decides, as for the C library. */
        const char *names[] = { "LC_ALL", "LC_CTYPE", "LANG" };
        size_t i;
        bool decided = false;
        for (i = 0; i < 3 && !decided; i++) {
            const char *v = getenv(names[i]);
            if (v != NULL && *v) {
                t->utf8 = env_has(names[i], "utf-8") || env_has(names[i], "utf8");
                decided = true;
            }
        }
#ifdef __APPLE__
        if (!decided) {
            t->utf8 = true; /* Terminal and iTerm use UTF-8 */
        }
#endif
    }
    t->truecolor = env_has("COLORTERM", "truecolor") || env_has("COLORTERM", "24bit");
#endif
    t->color = t->vt && getenv("NO_COLOR") == NULL;
    if (ascii) {
        t->utf8 = false;
    }
    term_update_size(t);
}

void term_update_size(struct term *t)
{
    int cols = 0, rows = 0;
    const char *c, *l;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (t->tty && GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        cols = info.srWindow.Right - info.srWindow.Left + 1;
        rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
#else
    struct winsize ws;
    if (t->tty && ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        cols = ws.ws_col;
        rows = ws.ws_row;
    }
#endif
    c = getenv("COLUMNS");
    l = getenv("LINES");
    if (cols <= 0) cols = c ? atoi(c) : 0;
    if (rows <= 0) rows = l ? atoi(l) : 0;
    t->cols = cols >= 20 ? cols : 80;
    t->rows = rows >= 8 ? rows : 24;
}

void term_enter(struct term *t, bool fullscreen)
{
#ifndef _WIN32
    if (t->keys && !g_term.raw && tcgetattr(STDIN_FILENO, &g_term.saved) == 0) {
        struct termios raw = g_term.saved;
        raw.c_lflag &= ~(tcflag_t)(ICANON | ECHO);  /* Ctrl-C still stops */
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        g_term.raw = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
    }
#else
    g_term.raw = t->keys;
#endif
    if (t->vt) {
        if (fullscreen && !g_term.alt_screen) {
            fputs("\x1b[?1049h\x1b[2J", stdout);
            g_term.alt_screen = true;
        }
        fputs("\x1b[?25l", stdout);
        g_term.cursor_hidden = true;
        fflush(stdout);
    }
}

void term_leave(struct term *t)
{
    (void)t;
    restore();
}

int term_key(const struct term *t)
{
#ifdef _WIN32
    int c;
    if (!t->keys || !g_term.raw || !_kbhit()) {
        return KEY_NONE;
    }
    c = _getch();
    if (c == 0 || c == 0xE0) {
        switch (_getch()) {
            case 72: return KEY_UP;
            case 80: return KEY_DOWN;
            case 75: return KEY_LEFT;
            case 77: return KEY_RIGHT;
            default: return KEY_NONE;
        }
    }
    return c;
#else
    unsigned char c[3];
    if (!t->keys || !g_term.raw || read(STDIN_FILENO, c, 1) != 1) {
        return KEY_NONE;
    }
    if (c[0] == 0x1b) {
        if (read(STDIN_FILENO, c + 1, 1) == 1 && (c[1] == '[' || c[1] == 'O') &&
            read(STDIN_FILENO, c + 2, 1) == 1) {
            switch (c[2]) {
                case 'A': return KEY_UP;
                case 'B': return KEY_DOWN;
                case 'C': return KEY_RIGHT;
                case 'D': return KEY_LEFT;
                default: break;
            }
        }
        return KEY_NONE;
    }
    return c[0];
#endif
}

/* ------------------------------------------------------------------ buffer */

void sb_putn(struct sbuf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 4096;
        char *p;
        while (cap < b->len + n + 1) cap *= 2;
        p = realloc(b->p, cap);
        if (p == NULL) {
            return; /* out of memory: drop this piece of the frame */
        }
        b->p = p;
        b->cap = cap;
    }
    memcpy(b->p + b->len, s, n);
    b->len += n;
    b->p[b->len] = '\0';
}

void sb_puts(struct sbuf *b, const char *s)
{
    sb_putn(b, s, strlen(s));
}

void sb_printf(struct sbuf *b, const char *fmt, ...)
{
    char tmp[512];
    int n;
    va_list ap;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n > 0) {
        sb_putn(b, tmp, (size_t)n < sizeof(tmp) ? (size_t)n : sizeof(tmp) - 1);
    }
}

void sb_spaces(struct sbuf *b, int n)
{
    static const char sp[] = "                                ";
    while (n > 0) {
        int k = n < 32 ? n : 32;
        sb_putn(b, sp, (size_t)k);
        n -= k;
    }
}

int u8len(const char *s)
{
    int n = 0;
    for (; *s; s++) {
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    }
    return n;
}

void sb_fit(struct sbuf *b, const char *s, int width)
{
    const char *p = s;
    int n = 0;
    while (*p) {
        if (((unsigned char)*p & 0xC0) != 0x80) {
            if (n == width) break;
            n++;
        }
        p++;
    }
    sb_putn(b, s, (size_t)(p - s));
}

void sb_flush(struct sbuf *b, FILE *f)
{
    if (b->len) {
        fwrite(b->p, 1, b->len, f);
        b->len = 0;
    }
    fflush(f);
}

void sb_free(struct sbuf *b)
{
    free(b->p);
    memset(b, 0, sizeof(*b));
}

/* ------------------------------------------------------------------ colour */

static int cube(int v)
{
    /* The 256-colour cube levels are 0, 95, 135, 175, 215, 255. */
    return v < 48 ? 0 : v < 115 ? 1 : (v - 35) / 40;
}

static int to256(struct rgb c)
{
    static const int lv[6] = { 0, 95, 135, 175, 215, 255 };
    int r = cube(c.r), g = cube(c.g), b = cube(c.b);
    int gray = ((int)c.r + c.g + c.b) / 3;
    int gi = gray < 8 ? 0 : gray > 238 ? 23 : (gray - 8) / 10;
    int gv = 8 + 10 * gi;
    long dc = (long)(lv[r] - c.r) * (lv[r] - c.r) + (long)(lv[g] - c.g) * (lv[g] - c.g) +
              (long)(lv[b] - c.b) * (lv[b] - c.b);
    long dg = (long)(gv - c.r) * (gv - c.r) + (long)(gv - c.g) * (gv - c.g) + (long)(gv - c.b) * (gv - c.b);
    return dg < dc ? 232 + gi : 16 + 36 * r + 6 * g + b;
}

static void color(struct sbuf *b, const struct term *t, struct rgb c, int layer)
{
    if (!t->color) {
        return;
    }
    if (t->truecolor) {
        sb_printf(b, "\x1b[%d;2;%u;%u;%um", layer, c.r, c.g, c.b);
    } else {
        sb_printf(b, "\x1b[%d;5;%dm", layer, to256(c));
    }
}

void sb_fg(struct sbuf *b, const struct term *t, struct rgb c)
{
    color(b, t, c, 38);
}

void sb_bg(struct sbuf *b, const struct term *t, struct rgb c)
{
    color(b, t, c, 48);
}

void sb_reset(struct sbuf *b, const struct term *t)
{
    if (t->color) {
        sb_puts(b, "\x1b[0m");
    }
}

struct rgb palette(double x)
{
    static const struct {
        double x;
        struct rgb c;
    } stops[] = {
        { 0.00, { 11, 13, 10 } },    /* night */
        { 0.30, { 40, 52, 30 } },    /* dark olive */
        { 0.55, { 112, 126, 64 } },  /* olive */
        { 0.78, { 186, 196, 120 } }, /* light olive */
        { 0.92, { 240, 228, 150 } }, /* pale yellow */
        { 1.00, { 255, 255, 244 } },
    };
    size_t i;
    struct rgb c;
    if (x <= 0) return stops[0].c;
    if (x >= 1) return stops[5].c;
    for (i = 1; x > stops[i].x; i++) {
    }
    {
        double f = (x - stops[i - 1].x) / (stops[i].x - stops[i - 1].x);
        const struct rgb *a = &stops[i - 1].c, *z = &stops[i].c;
        c.r = (unsigned char)(a->r + f * (z->r - a->r) + 0.5);
        c.g = (unsigned char)(a->g + f * (z->g - a->g) + 0.5);
        c.b = (unsigned char)(a->b + f * (z->b - a->b) + 0.5);
    }
    return c;
}
