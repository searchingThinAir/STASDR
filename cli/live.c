/*
 * sta-cli: live views in the terminal (spectrum, waterfall, signal level) and a test tone.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#include "common.h"
#include "dsp.h"
#include "term.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TWO_PI 6.283185307179586
#define MAX_ROWS 400

enum view { VIEW_SPECTRUM, VIEW_WATERFALL, VIEW_LEVEL };
static const char *const view_cmd[] = { "fft", "waterfall", "level" };
static const char *const view_title[] = { "SPECTRUM", "WATERFALL", "SIGNAL LEVEL" };

struct live_opts {
    enum view view;
    uint64_t freq, rate, bw;
    int gain;
    bool gain_set;          /* manual gain; otherwise AGC */
    unsigned channel;       /* 0: channel 1, 1: channel 2 */
    unsigned size;          /* FFT points */
    double fps;             /* display updates per second */
    int avg;                /* frames in the running average; 1 = none */
    long frames;            /* stop after this many updates; 0 = until q or Ctrl-C */
    bool hold, ascii, scale_fixed;
    double scale_lo, scale_hi;
    const char *file;       /* show a recording instead of the module */
    bool cf32;
};

struct source {
    struct stasdr *dev;
    stasdr_channel ch;
    bool streaming;
    FILE *file;
    bool cf32, loop;
    float *fbuf;
    unsigned fcap;
    uint64_t overruns;        /* reads that reported dropped samples */
    double last_drop;         /* when the last one did (now_seconds) */
};

struct live {
    struct live_opts o;
    struct term t;
    struct sbuf sb;
    struct source src;
    struct fft fft;
    double rate;              /* actual sample rate */
    uint64_t freq;            /* current centre frequency */
    int gain;
    bool agc;
    double *acc, *avg, *hold; /* per FFT bin, linear power */
    unsigned nacc;            /* FFTs added to acc since the last update */
    bool have_avg;
    double *col, *colhold;    /* per screen column, dBFS */
    int ncol;
    double lo, hi;            /* display scale, dBFS */
    bool scale_set, paused, quit;
    double peak_db, peak_hz, floor_db;
    double sum, peak;         /* level: power sum and largest sample this update */
    uint64_t count, clipped, clipped_total;
    double rms_db, pk_db;
    long frames;
    int drawn_cols, drawn_rows; /* waterfall: the layout on screen */
    char msg[96];
    double msg_until;
    uint64_t overruns_shown;  /* plain text: drops already reported */
    int err;                  /* a library error that stopped the view */
};

/* A drop in the last two seconds: the warning goes away once the stream is clean again
 * (a single short USB gap shouldn't leave it on for the whole session). */
static bool dropping(const struct live *L)
{
    return L->src.overruns > 0 && now_seconds() - L->src.last_drop < 2.0;
}

/* ------------------------------------------------------------------ options */

static bool parse_scale(const char *s, struct live_opts *o)
{
    char *end;
    double lo, hi;
    lo = strtod(s, &end);
    if (end == s || *end != ':') return false;
    s = end + 1;
    hi = strtod(s, &end);
    if (end == s || *end != '\0' || hi < lo + 1) return false;
    o->scale_lo = lo;
    o->scale_hi = hi;
    o->scale_fixed = true;
    return true;
}

static int parse_live(int argc, char **argv, enum view view, struct live_opts *o)
{
    int i;
    bool rate_set = false;
    const char *freq_arg = NULL;

    memset(o, 0, sizeof(*o));
    o->view = view;
    o->rate = 10000000;
    o->size = 1024;
    o->fps = view == VIEW_SPECTRUM ? 15 : 10;
    o->avg = 1;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        double d;
#define NEED_VALUE() do { if (v == NULL) { fprintf(stderr, "sta-cli: %s needs a value\n", a); return 2; } i++; } while (0)
        if (!strcmp(a, "-f") || !strcmp(a, "--freq")) {
            NEED_VALUE();
            if (!freq_any(v, &d)) goto bad;
            freq_arg = v;
        } else if (!strcmp(a, "-r") || !strcmp(a, "--rate")) {
            NEED_VALUE();
            if (!parse_rate(v, &o->rate)) goto bad;
            rate_set = true;
        } else if (!strcmp(a, "-b") || !strcmp(a, "--bandwidth")) {
            NEED_VALUE();
            if (!parse_u64(v, &o->bw)) goto bad;
        } else if (!strcmp(a, "-g") || !strcmp(a, "--gain")) {
            NEED_VALUE();
            if (!parse_value(v, &d)) goto bad;
            o->gain = (int)lround(d);
            o->gain_set = true;
        } else if (!strcmp(a, "--agc")) {
            o->gain_set = false;
        } else if (!strcmp(a, "-c") || !strcmp(a, "--channel")) {
            NEED_VALUE();
            if (strcmp(v, "1") != 0 && strcmp(v, "2") != 0) goto bad;
            o->channel = (unsigned)(v[0] - '1');
        } else if (view != VIEW_LEVEL && !strcmp(a, "--size")) {
            NEED_VALUE();
            if (!parse_value(v, &d) || d < 64 || d > 65536 || d != floor(d) ||
                (((unsigned)d) & ((unsigned)d - 1)) != 0) goto bad;
            o->size = (unsigned)d;
        } else if (!strcmp(a, "--fps")) {
            NEED_VALUE();
            if (!parse_value(v, &d) || d < 0.1 || d > 60) goto bad;
            o->fps = d;
        } else if (view == VIEW_SPECTRUM && !strcmp(a, "--avg")) {
            NEED_VALUE();
            if (!parse_value(v, &d) || d < 1 || d > 1000) goto bad;
            o->avg = (int)d;
        } else if (view == VIEW_SPECTRUM && !strcmp(a, "--hold")) {
            o->hold = true;
        } else if (view != VIEW_LEVEL && !strcmp(a, "--scale")) {
            NEED_VALUE();
            if (!parse_scale(v, o)) goto bad;
        } else if (!strcmp(a, "--frames")) {
            NEED_VALUE();
            if (!parse_value(v, &d) || d < 1) goto bad;
            o->frames = (long)d;
        } else if (!strcmp(a, "--ascii")) {
            o->ascii = true;
        } else if (!strcmp(a, "-i") || !strcmp(a, "--input")) {
            NEED_VALUE();
            o->file = v;
        } else if (!strcmp(a, "--format")) {
            NEED_VALUE();
            if (!strcmp(v, "cf32")) o->cf32 = true;
            else if (strcmp(v, "sc16") != 0) goto bad;
        } else {
            fprintf(stderr, "sta-cli: unknown option %s (see 'sta-cli help %s')\n", a, view_cmd[view]);
            return 2;
        }
        continue;
bad:
        fprintf(stderr, "sta-cli: invalid value for %s: %s\n", a, v ? v : "");
        return 2;
#undef NEED_VALUE
    }
    if (freq_arg != NULL) {
        double hz;
        if (o->file != NULL) {   /* a recording: the frequency only labels the axis */
            freq_any(freq_arg, &hz);
            o->freq = (uint64_t)llround(hz);
        } else if (!parse_freq(freq_arg, &o->freq)) {
            return 2;
        }
    }
    if (o->file == NULL && o->freq == 0) {
        fprintf(stderr, "sta-cli: %s needs -f <frequency> (or -i <file> to show a recording)\n", view_cmd[view]);
        return 2;
    }
    if (o->file != NULL && !rate_set) {
        fprintf(stderr, "sta-cli: with -i, give the sample rate of the recording with -r\n");
        return 2;
    }
    if (o->bw == 0) {
        o->bw = o->rate * 8 / 10;
    }
    return 0;
}

/* ------------------------------------------------------------------ radio */

static int tune_channel(struct stasdr *dev, stasdr_channel ch, uint64_t freq, uint64_t rate, uint64_t bw,
                        bool gain_set, int gain, double *rate_out, double *bw_out)
{
    stasdr_sample_rate r;
    stasdr_bandwidth b;
    int status;
    if ((status = stasdr_set_sample_rate(dev, ch, (stasdr_sample_rate)rate, &r)) != 0) return fail("sample rate", status);
    if ((status = stasdr_set_bandwidth(dev, ch, (stasdr_bandwidth)bw, &b)) != 0) return fail("bandwidth", status);
    if ((status = stasdr_set_frequency(dev, ch, freq)) != 0) return fail("frequency", status);
    if (STASDR_CHANNEL_IS_TX(ch) == 0) {
        status = stasdr_set_gain_mode(dev, ch, gain_set ? STASDR_GAIN_MGC : STASDR_GAIN_DEFAULT);
        if (status != 0) return fail("gain mode", status);
    }
    if (gain_set && (status = stasdr_set_gain(dev, ch, gain)) != 0) return fail("gain", status);
    if (rate_out) *rate_out = r;
    if (bw_out) *bw_out = b;
    return 0;
}

static int source_open(struct source *s, const struct live_opts *o, double *rate)
{
    int status;
    memset(s, 0, sizeof(*s));
    if (o->file != NULL) {
        s->file = fopen(o->file, "rb");
        if (s->file == NULL) {
            fprintf(stderr, "sta-cli: cannot read %s: %s\n", o->file, strerror(errno));
            return 1;
        }
        s->cf32 = o->cf32;
        *rate = (double)o->rate;
        return 0;
    }
    if (open_device(&s->dev) != 0) return 1;
    s->ch = STASDR_CHANNEL_RX(o->channel);
    if (tune_channel(s->dev, s->ch, o->freq, o->rate, o->bw, o->gain_set, o->gain, rate, NULL) != 0) return 1;
    status = stasdr_sync_config(s->dev, STASDR_RX_X1, STASDR_FORMAT_SC16_Q11_META, 32, 16384, 16, 3500);
    if (status != 0) return fail("stream setup", status);
    if ((status = stasdr_enable_module(s->dev, s->ch, true)) != 0) return fail("enable RX", status);
    s->streaming = true;
    return 0;
}

static void source_close(struct source *s)
{
    if (s->dev != NULL) {
        if (s->streaming) stasdr_enable_module(s->dev, s->ch, false);
        stasdr_close(s->dev);
    }
    if (s->file != NULL) fclose(s->file);
    free(s->fbuf);
    memset(s, 0, sizeof(*s));
}

/* Read up to n samples. Returns the number read, 0 at the end of a file, or a negative
 * library error (-1000 for a file read error). */
static long source_read(struct source *s, int16_t *iq, unsigned n)
{
    if (s->dev != NULL) {
        struct stasdr_metadata meta;
        int status;
        memset(&meta, 0, sizeof(meta));
        meta.flags = STASDR_META_FLAG_RX_NOW;
        status = stasdr_sync_rx(s->dev, iq, n, &meta, 5000);
        if (status != 0) return status < 0 ? status : -1;
        if (meta.status & STASDR_META_STATUS_OVERRUN) {
            s->overruns++;
            s->last_drop = now_seconds();
        }
        return (long)meta.actual_count;
    } else {
        bool rewound = false;
        for (;;) {
            size_t got, i;
            if (s->cf32) {
                if (s->fcap < n) {
                    float *p = realloc(s->fbuf, (size_t)n * 2 * sizeof(float));
                    if (p == NULL) return -1000;
                    s->fbuf = p;
                    s->fcap = n;
                }
                got = fread(s->fbuf, sizeof(float) * 2, n, s->file);
                for (i = 0; i < 2 * got; i++) {
                    double v = s->fbuf[i] * 2048.0;
                    iq[i] = (int16_t)(v >= 2047 ? 2047 : v <= -2048 ? -2048 : lround(v));
                }
            } else {
                got = fread(iq, sizeof(int16_t) * 2, n, s->file);
            }
            if (got > 0) return (long)got;
            if (ferror(s->file)) return -1000;
            if (!s->loop || rewound) return 0;
            rewind(s->file);
            rewound = true;
        }
    }
}

/* ------------------------------------------------------------------ formatting */

static void fmt_freq(char *out, size_t cap, double hz)
{
    snprintf(out, cap, "%.3f MHz", hz / 1e6);
}

static void fmt_rate(char *out, size_t cap, double hz)
{
    if (hz >= 1e6) snprintf(out, cap, "%.2f MSPS", hz / 1e6);
    else snprintf(out, cap, "%.0f kSPS", hz / 1e3);
}

static void fmt_bin(char *out, size_t cap, double hz)
{
    if (hz >= 1e6) snprintf(out, cap, "%.2f MHz", hz / 1e6);
    else if (hz >= 1e3) snprintf(out, cap, "%.2f kHz", hz / 1e3);
    else snprintf(out, cap, "%.0f Hz", hz);
}

static void set_msg(struct live *L, const char *fmt, double arg)
{
    snprintf(L->msg, sizeof(L->msg), fmt, arg);
    L->msg_until = now_seconds() + 2.5;
}

/* Colour that is emitted only when it changes. */
struct pen {
    const struct term *t;
    struct sbuf *b;
    long fg, bg;
};

static long rgb_key(struct rgb c)
{
    return ((long)c.r << 16) | ((long)c.g << 8) | c.b;
}

static void pen_fg(struct pen *p, struct rgb c)
{
    if (p->fg != rgb_key(c)) {
        sb_fg(p->b, p->t, c);
        p->fg = rgb_key(c);
    }
}

static void pen_bg(struct pen *p, struct rgb c)
{
    if (p->bg != rgb_key(c)) {
        sb_bg(p->b, p->t, c);
        p->bg = rgb_key(c);
    }
}

static void pen_reset(struct pen *p)
{
    if (p->fg != -1 || p->bg != -1) sb_reset(p->b, p->t);
    p->fg = p->bg = -1;
}

/* End a screen line: clear what is left of it from the previous frame. */
static void eol(struct live *L, struct pen *p)
{
    pen_reset(p);
    if (L->t.vt) sb_puts(&L->sb, "\x1b[K");
}

static void header(struct live *L, struct pen *p)
{
    char line[256], a[32], b[32], c[32], g[32];
    struct live_opts *o = &L->o;
    int width = L->t.cols - 1, used;

    fmt_rate(b, sizeof(b), L->rate);
    if (o->view != VIEW_LEVEL) fmt_bin(c, sizeof(c), L->rate / o->size);
    if (o->file != NULL) {
        snprintf(line, sizeof(line), "%s", o->file);
    } else {
        fmt_freq(a, sizeof(a), (double)L->freq);
        if (L->agc) {
            int now = 0;
            if (stasdr_get_gain(L->src.dev, L->src.ch, &now) == 0) snprintf(g, sizeof(g), "AGC %d dB", now);
            else snprintf(g, sizeof(g), "AGC");
        } else {
            snprintf(g, sizeof(g), "gain %d dB", L->gain);
        }
        snprintf(line, sizeof(line), "RX%u %s %s %s %s", o->channel + 1, L->t.utf8 ? "·" : "-", a,
                 L->t.utf8 ? "·" : "-", g);
    }
    used = 1 + 7 + 2 + (int)strlen(view_title[o->view]) + 3;
    sb_puts(&L->sb, " ");
    pen_fg(p, C_OLIVE);
    sb_puts(&L->sb, "STA-SDR  ");
    pen_fg(p, C_TEXT);
    sb_puts(&L->sb, view_title[o->view]);
    sb_puts(&L->sb, "   ");
    pen_fg(p, C_DIM);
    {
        char rest[320];
        if (o->view == VIEW_LEVEL) {
            snprintf(rest, sizeof(rest), "%s %s %s", line, L->t.utf8 ? "·" : "-", b);
        } else {
            snprintf(rest, sizeof(rest), "%s %s %s %s bin %s", line, L->t.utf8 ? "·" : "-", b,
                     L->t.utf8 ? "·" : "-", c);
        }
        sb_fit(&L->sb, rest, width - used > 0 ? width - used : 0);
    }
    eol(L, p);
}

/* The status line: readings on the left, keys on the right if there is room. */
static void status_line(struct live *L, struct pen *p, const char *left, bool warn)
{
    const char *keys;
    int width = L->t.cols - 1, n = u8len(left), k;
    bool dev = L->o.file == NULL, u = L->t.utf8;

    if (L->o.view == VIEW_LEVEL) {
        keys = dev ? (u ? "↑↓ gain  a AGC  q quit" : "up/down gain  a AGC  q quit") : "q quit";
    } else if (L->o.view == VIEW_SPECTRUM) {
        keys = dev ? (u ? "←→ tune  ↑↓ gain  a AGC  h hold  r rescale  space pause  q quit"
                        : "left/right tune  up/down gain  a AGC  h hold  r rescale  space pause  q quit")
                   : "h hold  r rescale  space pause  q quit";
    } else {
        keys = dev ? (u ? "←→ tune  ↑↓ gain  a AGC  r rescale  space pause  q quit"
                        : "left/right tune  up/down gain  a AGC  r rescale  space pause  q quit")
                   : "r rescale  space pause  q quit";
    }
    if (!L->t.keys) keys = "Ctrl-C stops";
    sb_puts(&L->sb, " ");
    pen_fg(p, warn ? C_WARN : C_TEXT);
    sb_fit(&L->sb, left, width - 1);
    k = u8len(keys);
    if (L->t.tty && n + 1 + 3 + k <= width) {
        sb_spaces(&L->sb, width - 1 - n - k);
        pen_fg(p, C_DIM);
        sb_puts(&L->sb, keys);
    }
    pen_reset(p);
}

/* ------------------------------------------------------------------ spectrum */

static void make_columns(struct live *L, int w)
{
    const unsigned n = L->o.size;
    int c;
    if (w > L->ncol) {
        double *a = realloc(L->col, (size_t)w * sizeof(double));
        double *b = a ? realloc(L->colhold, (size_t)w * sizeof(double)) : NULL;
        if (a) L->col = a;
        if (b) L->colhold = b;
        if (!a || !b) return;
        L->ncol = w;
    }
    for (c = 0; c < w; c++) {
        unsigned k0 = (unsigned)((uint64_t)c * n / (unsigned)w), k1 = (unsigned)((uint64_t)(c + 1) * n / (unsigned)w), k;
        double m = 0, h = 0;
        if (k1 <= k0) k1 = k0 + 1;
        for (k = k0; k < k1; k++) {
            if (L->avg[k] > m) m = L->avg[k];
            if (L->hold[k] > h) h = L->hold[k];
        }
        L->col[c] = to_db(m);
        L->colhold[c] = to_db(h);
    }
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

/* Peak, noise floor (median bin) and the display scale. */
static void analyse(struct live *L)
{
    const unsigned n = L->o.size;
    unsigned k, kmax = 0;
    double *tmp = malloc(n * sizeof(double)), lo, hi;
    for (k = 0; k < n; k++) {
        if (L->avg[k] > L->avg[kmax]) kmax = k;
    }
    L->peak_db = to_db(L->avg[kmax]);
    L->peak_hz = (double)L->freq + ((double)kmax - n / 2.0) * L->rate / n;
    if (tmp != NULL) {
        memcpy(tmp, L->avg, n * sizeof(double));
        qsort(tmp, n, sizeof(double), cmp_double);
        L->floor_db = to_db(tmp[n / 2]);
        free(tmp);
    }
    if (L->o.scale_fixed) {
        L->lo = L->o.scale_lo;
        L->hi = L->o.scale_hi;
        return;
    }
    lo = floor(L->floor_db / 10) * 10 - 10;
    hi = ceil((L->peak_db + 3) / 10) * 10;
    if (hi < lo + 40) hi = lo + 40;
    if (!L->scale_set) {
        L->lo = lo;
        L->hi = hi;
        L->scale_set = true;
        return;
    }
    /* follow at once when the signal outgrows the scale; shrink only after a big change */
    if (hi > L->hi || hi < L->hi - 20) L->hi = hi;
    if (lo < L->lo || lo > L->lo + 20) L->lo = lo;
    if (L->hi < L->lo + 40) L->hi = L->lo + 40;
}

/* Frequency ticks: a 1-2-2.5-5 step whose labels fit, in MHz. */
static int freq_ticks(double f0, double f1, int w, int *tick_col, double *tick_f, int max, int *decimals)
{
    static const double mult[] = { 1, 2, 2.5, 5 };
    double span = (f1 - f0) / 1e6, step = 1;
    int e, m, d = 0, n = 0;
    bool found = false;
    for (e = -4; e <= 4 && !found; e++) {
        for (m = 0; m < 4 && !found; m++) {
            char tmp[32];
            double x;
            int lw;
            step = mult[m] * pow(10, e);
            for (d = 0; d < 6; d++) {
                x = step * pow(10, d);
                if (fabs(x - floor(x + 0.5)) < 1e-6) break;
            }
            lw = snprintf(tmp, sizeof(tmp), "%.*f", d, fabs(f0) > fabs(f1) ? f0 / 1e6 : f1 / 1e6);
            if (step / span * w >= lw + 3) found = true;
        }
    }
    {
        double f = ceil(f0 / 1e6 / step) * step;
        for (; f <= f1 / 1e6 + 1e-9 && n < max; f += step) {
            int c = (int)floor((f - f0 / 1e6) / span * w);
            if (c < 0 || c >= w) continue;
            tick_col[n] = c;
            tick_f[n] = fabs(f) < step * 1e-6 ? 0.0 : f; /* no "-0.0" */
            n++;
        }
    }
    *decimals = d;
    return n;
}

struct ticks {
    int n, decimals;
    int col[64];
    double mhz[64];
};

static void make_ticks(struct live *L, int w, struct ticks *tk)
{
    double f0 = (double)L->freq - L->rate / 2, f1 = (double)L->freq + L->rate / 2;
    tk->n = freq_ticks(f0, f1, w, tk->col, tk->mhz, 64, &tk->decimals);
}

/* The frequency axis line, with ticks pointing at the plot above (spectrum) or below (waterfall). */
static void axis_line(struct live *L, struct pen *p, int left, int w, const struct ticks *tk, bool below_plot)
{
    bool u = L->t.utf8;
    int c, i = 0;
    pen_fg(p, C_DIM);
    if (left > 0) {
        sb_spaces(&L->sb, left - 1);
        sb_puts(&L->sb, u ? "└" : "+");
    }
    for (c = 0; c < w; c++) {
        bool tick = i < tk->n && tk->col[i] == c;
        if (tick) i++;
        if (u) sb_puts(&L->sb, tick ? (below_plot ? "┴" : "┬") : "─");
        else sb_puts(&L->sb, tick ? "+" : "-");
    }
    eol(L, p);
    sb_puts(&L->sb, "\n");
}

static void label_line(struct live *L, struct pen *p, int left, int w, const struct ticks *tk)
{
    char labels[1024];
    int len = left + w, last = -2, i;
    if (len > (int)sizeof(labels) - 1) len = (int)sizeof(labels) - 1;
    memset(labels, ' ', (size_t)len);
    labels[len] = '\0';
    for (i = 0; i < tk->n; i++) {
        char tmp[32];
        int lw = snprintf(tmp, sizeof(tmp), "%.*f", tk->decimals, tk->mhz[i]);
        int start = left + tk->col[i] - lw / 2;
        if (start < 0) start = 0;
        if (start + lw > len) start = len - lw;
        if (start <= last) continue; /* would touch the previous label */
        memcpy(labels + start, tmp, (size_t)lw);
        last = start + lw;
    }
    if (last + 5 <= len) memcpy(labels + len - 4, " MHz", 4);
    pen_fg(p, C_DIM);
    sb_puts(&L->sb, labels);
    eol(L, p);
}

static void render_spectrum(struct live *L)
{
    static const char *const eighths[9] = { " ", "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█" };
    struct term *t = &L->t;
    struct pen p = { &L->t, &L->sb, -1, -1 };
    const int lw = 6; /* "-120 ┤" */
    int w, ph, r, c, peak_col, peak_top, step_db = 10, label_at[MAX_ROWS];
    double d, peak_h;
    char left[200], a[32];
    bool u = t->utf8;

    term_update_size(t);
    w = t->cols - lw - 1;
    if (w < 10) w = 10;
    ph = t->rows - 5;
    if (ph < 4) ph = 4;
    if (ph > MAX_ROWS) ph = MAX_ROWS;
    make_columns(L, w);
    if (L->ncol < w) return;
    d = (L->hi - L->lo) / ph;

    /* dB labels: a 5/10/20/25/50 dB step at least two rows apart */
    {
        static const int steps[] = { 5, 10, 20, 25, 50, 100 };
        double v;
        size_t i;
        for (i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
            step_db = steps[i];
            if (step_db / d >= 2.0) break;
        }
        for (r = 0; r < ph; r++) label_at[r] = 9999;
        for (v = ceil(L->lo / step_db) * step_db; v <= L->hi + 1e-9; v += step_db) {
            int row = (int)floor((L->hi - v) / d + 0.5);
            if (row >= 0 && row < ph) label_at[row] = (int)v;
        }
    }
    peak_col = (int)floor(((L->peak_hz - (double)L->freq) / L->rate + 0.5) * w);
    if (peak_col < 0) peak_col = 0;
    if (peak_col >= w) peak_col = w - 1;
    /* the marker sits on the first empty cell above the peak's bar */
    peak_h = (L->col[peak_col] - L->lo) / d;
    peak_top = (int)floor(peak_h) + ((peak_h - floor(peak_h)) * 8 >= 1 && u ? 1 : (peak_h - floor(peak_h)) >= 0.5 ? 1 : 0);

    if (t->vt) sb_puts(&L->sb, "\x1b[H");
    header(L, &p);
    sb_puts(&L->sb, "\n");
    eol(L, &p);
    sb_puts(&L->sb, "\n");

    for (r = 0; r < ph; r++) {
        int bot = ph - 1 - r; /* rows from the bottom */
        bool grid = label_at[r] != 9999;
        struct rgb bar = palette(0.42 + 0.58 * (bot + 1) / ph);
        pen_fg(&p, C_DIM);
        if (grid) sb_printf(&L->sb, "%4d %s", label_at[r], u ? "┤" : "+");
        else sb_printf(&L->sb, "     %s", u ? "│" : "|");
        for (c = 0; c < w; c++) {
            double h = (L->col[c] - L->lo) / d, fill = h - bot;
            if (fill >= 1) {
                pen_fg(&p, bar);
                sb_puts(&L->sb, u ? eighths[8] : "#");
            } else if (fill > 0 && (u ? (int)(fill * 8) > 0 : fill >= 0.5)) {
                pen_fg(&p, bar);
                sb_puts(&L->sb, u ? eighths[(int)(fill * 8)] : ".");
            } else if (c == peak_col && peak_top == bot && L->peak_db > L->floor_db + 6) {
                pen_fg(&p, C_MARK);
                sb_puts(&L->sb, u ? "▼" : "v");
            } else if (L->o.hold && (int)floor((L->colhold[c] - L->lo) / d) == bot) {
                pen_fg(&p, C_WARN);
                sb_puts(&L->sb, u ? "─" : "~");
            } else if (grid && c % 2 == 1) {
                pen_fg(&p, C_DIM);
                sb_puts(&L->sb, u ? "·" : "-");
            } else {
                sb_puts(&L->sb, " ");
            }
        }
        eol(L, &p);
        sb_puts(&L->sb, "\n");
    }
    {
        struct ticks tk;
        make_ticks(L, w, &tk);
        axis_line(L, &p, lw, w, &tk, true);
        label_line(L, &p, lw, w, &tk);
        sb_puts(&L->sb, "\n");
    }

    fmt_freq(a, sizeof(a), L->peak_hz);
    if (L->paused) {
        snprintf(left, sizeof(left), "PAUSED");
    } else if (L->msg[0] && now_seconds() < L->msg_until) {
        snprintf(left, sizeof(left), "%s", L->msg);
    } else {
        snprintf(left, sizeof(left), "%s %s  %.1f dBFS   floor %.1f dBFS/bin%s", u ? "▼" : "Peak", a, L->peak_db,
                 L->floor_db, dropping(L) ? "   samples dropped" : "");
    }
    status_line(L, &p, left, dropping(L) && !L->paused);
    sb_puts(&L->sb, t->vt ? "\x1b[K" : "\n\n");
    sb_flush(&L->sb, stdout);
}

/* ------------------------------------------------------------------ waterfall */

/* The waterfall's bottom line (terminal only). */
static void waterfall_status(struct live *L, struct pen *p)
{
    char left[200], a[32];
    sb_printf(&L->sb, "\x1b[%d;1H", L->t.rows);
    fmt_freq(a, sizeof(a), L->peak_hz);
    if (L->paused) snprintf(left, sizeof(left), "PAUSED");
    else if (L->msg[0] && now_seconds() < L->msg_until) snprintf(left, sizeof(left), "%s", L->msg);
    else snprintf(left, sizeof(left), "%s %s  %.1f dBFS   scale %.0f to %.0f dBFS%s", L->t.utf8 ? "▼" : "Peak", a,
                  L->peak_db, L->lo, L->hi, dropping(L) ? "   samples dropped" : "");
    status_line(L, p, left, dropping(L) && !L->paused);
    sb_puts(&L->sb, "\x1b[K");
}

/* Redraw just the status line, e.g. to show PAUSED. */
static void render_status(struct live *L)
{
    struct pen p = { &L->t, &L->sb, -1, -1 };
    if (!L->have_avg || !L->t.vt) return;
    if (L->o.view == VIEW_SPECTRUM) {
        render_spectrum(L);
        return;
    }
    if (L->o.view == VIEW_WATERFALL) waterfall_status(L, &p);
    sb_flush(&L->sb, stdout);
}

static void render_waterfall(struct live *L)
{
    static const char *const shade_u[5] = { " ", "░", "▒", "▓", "█" };
    static const char ramp[] = " .:-=+*#%@";
    struct term *t = &L->t;
    struct pen p = { &L->t, &L->sb, -1, -1 };
    struct ticks tk;
    int w, c;
    bool u = t->utf8;

    term_update_size(t);
    w = t->cols - 1;
    make_columns(L, w);
    if (L->ncol < w) return;

    if (t->vt && (t->cols != L->drawn_cols || t->rows != L->drawn_rows)) {
        /* (re)draw the fixed part and scroll only the rows between it and the status line */
        sb_puts(&L->sb, "\x1b[r\x1b[2J\x1b[H");
        header(L, &p);
        sb_puts(&L->sb, "\n");
        make_ticks(L, w, &tk);
        label_line(L, &p, 0, w, &tk);
        sb_puts(&L->sb, "\n");
        axis_line(L, &p, 0, w, &tk, false);
        sb_printf(&L->sb, "\x1b[4;%dr", t->rows - 1);
        L->drawn_cols = t->cols;
        L->drawn_rows = t->rows;
    } else if (!t->vt && L->frames == 0) {
        header(L, &p);
        sb_puts(&L->sb, "\n");
        make_ticks(L, w, &tk);
        label_line(L, &p, 0, w, &tk);
        sb_puts(&L->sb, "\n");
        axis_line(L, &p, 0, w, &tk, false);
    }

    if (t->vt) {
        sb_puts(&L->sb, "\x1b[1;1H");
        header(L, &p);
        sb_puts(&L->sb, "\x1b[4;1H\x1b[L");
    }
    for (c = 0; c < w; c++) {
        double x = (L->col[c] - L->lo) / (L->hi - L->lo);
        if (x < 0) x = 0;
        if (x > 1) x = 1;
        if (t->color) {
            pen_bg(&p, palette(floor(x * 31 + 0.5) / 31));
            sb_puts(&L->sb, " ");
        } else if (u) {
            sb_puts(&L->sb, shade_u[(int)(x * 4.999)]);
        } else {
            sb_putn(&L->sb, &ramp[(int)(x * 9.999)], 1);
        }
    }
    pen_reset(&p);

    if (t->vt) {
        waterfall_status(L, &p);
    } else {
        sb_puts(&L->sb, "\n");
    }
    sb_flush(&L->sb, stdout);
}

/* ------------------------------------------------------------------ level */

static void level_bar(struct live *L, struct pen *p, double db, int w, struct rgb col)
{
    static const char *const part[8] = { "", "▏", "▎", "▍", "▌", "▋", "▊", "▉" };
    double cells = (db + 80) / 80 * w;
    int c, full;
    bool u = L->t.utf8;
    if (cells < 0) cells = 0;
    if (cells > w) cells = w;
    full = (int)cells;
    pen_fg(p, col);
    for (c = 0; c < full; c++) sb_puts(&L->sb, u ? "█" : "#");
    if (full < w) {
        int e = (int)((cells - full) * 8);
        if (u && e > 0) {
            sb_puts(&L->sb, part[e]);
            c++;
        } else if (!u && cells - full >= 0.5) {
            sb_puts(&L->sb, "=");
            c++;
        }
    }
    pen_fg(p, C_DIM);
    for (; c < w; c++) sb_puts(&L->sb, u ? "░" : "-");
}

static void render_level(struct live *L)
{
    struct term *t = &L->t;
    struct pen p = { &L->t, &L->sb, -1, -1 };
    int w, i;
    char left[160];
    bool clip = L->clipped > 0;

    L->rms_db = to_db(L->sum / (double)L->count / (2048.0 * 2048.0));
    L->pk_db = to_db(L->peak / (2048.0 * 2048.0));
    if (!t->tty) {
        printf("RMS %6.1f dBFS  peak %6.1f dBFS  clipped %" PRIu64 "%s\n", L->rms_db, L->pk_db, L->clipped,
               L->src.overruns > L->overruns_shown ? "  (samples dropped)" : "");
        L->overruns_shown = L->src.overruns;
        fflush(stdout);
        return;
    }
    term_update_size(t);
    w = t->cols - 27;
    if (w > 64) w = 64;
    if (w < 10) w = 10;
    if (L->frames > 0 && t->vt) sb_puts(&L->sb, "\x1b[4F");
    header(L, &p);
    sb_puts(&L->sb, "\n");
    sb_printf(&L->sb, " RMS   %6.1f dBFS  ", L->rms_db);
    level_bar(L, &p, L->rms_db, w, L->rms_db > -6 ? C_WARN : C_OLIVE);
    eol(L, &p);
    sb_puts(&L->sb, "\n");
    pen_fg(&p, clip ? C_BAD : C_TEXT);
    sb_printf(&L->sb, " Peak  %6.1f dBFS  ", L->pk_db);
    level_bar(L, &p, L->pk_db, w, clip ? C_BAD : L->pk_db > -6 ? C_WARN : C_OLIVE);
    eol(L, &p);
    sb_puts(&L->sb, "\n");
    {
        char scale[160];
        memset(scale, ' ', sizeof(scale));
        for (i = 0; i <= 4; i++) {
            char tmp[8];
            int n = snprintf(tmp, sizeof(tmp), "%d", -80 + 20 * i);
            int at = 20 + (int)((double)i / 4 * w) - n / 2;
            if (i == 4) at = 20 + w - n;
            memcpy(scale + at, tmp, (size_t)n);
        }
        scale[20 + w + 1] = '\0';
        pen_fg(&p, C_DIM);
        sb_puts(&L->sb, scale);
        sb_puts(&L->sb, "dBFS");
        eol(L, &p);
        sb_puts(&L->sb, "\n");
    }
    if (L->msg[0] && now_seconds() < L->msg_until) snprintf(left, sizeof(left), "%s", L->msg);
    else snprintf(left, sizeof(left), "%s%s", clip ? "CLIPPING: lower the gain" : "no clipping",
                  dropping(L) ? "   samples dropped" : "");
    status_line(L, &p, left, clip);
    sb_puts(&L->sb, "\x1b[K");
    sb_flush(&L->sb, stdout);
}

/* ------------------------------------------------------------------ the loop */

static void process(struct live *L, const int16_t *iq, unsigned got, unsigned budget)
{
    unsigned off;
    if (L->o.view == VIEW_LEVEL) {
        unsigned i;
        for (i = 0; i < got; i++) {
            int si = iq[2 * i], sq = iq[2 * i + 1];
            double pw = (double)si * si + (double)sq * sq;
            L->sum += pw;
            if (pw > L->peak) L->peak = pw;
            if (si >= 2047 || si <= -2048 || sq >= 2047 || sq <= -2048) L->clipped++;
        }
        L->count += got;
        return;
    }
    for (off = 0; off + L->o.size <= got && L->nacc < budget; off += L->o.size) {
        fft_power(&L->fft, iq + 2 * off, L->acc);
        L->nacc++;
    }
}

static bool frame_ready(const struct live *L)
{
    return L->o.view == VIEW_LEVEL ? L->count > 0 : L->nacc > 0;
}

static void frame(struct live *L)
{
    const unsigned n = L->o.size;
    unsigned k;
    if (L->o.view == VIEW_LEVEL) {
        render_level(L);
        L->clipped_total += L->clipped;
        L->sum = L->peak = 0;
        L->count = L->clipped = 0;
        L->frames++;
        return;
    }
    for (k = 0; k < n; k++) {
        double v = L->acc[k] / L->nacc;
        L->avg[k] = (L->have_avg && L->o.avg > 1) ? L->avg[k] + (v - L->avg[k]) / L->o.avg : v;
        if (!L->have_avg || !L->o.hold || L->avg[k] > L->hold[k]) L->hold[k] = L->avg[k];
        L->acc[k] = 0;
    }
    L->have_avg = true;
    L->nacc = 0;
    analyse(L);
    if (L->o.view == VIEW_SPECTRUM) render_spectrum(L);
    else render_waterfall(L);
    L->frames++;
}

static void change_gain(struct live *L, int delta)
{
    int g = L->gain, status;
    if (L->agc && stasdr_get_gain(L->src.dev, L->src.ch, &g) != 0) g = L->gain;
    if ((status = stasdr_set_gain_mode(L->src.dev, L->src.ch, STASDR_GAIN_MGC)) == 0) {
        L->agc = false;
        status = stasdr_set_gain(L->src.dev, L->src.ch, g + delta);
    }
    if (status == 0) {
        stasdr_get_gain(L->src.dev, L->src.ch, &L->gain);
        set_msg(L, "gain %.0f dB", L->gain);
    } else {
        set_msg(L, "gain %.0f dB is out of range", g + delta);
    }
}

static void handle_keys(struct live *L)
{
    int k;
    bool dev = L->src.dev != NULL;
    while ((k = term_key(&L->t)) != KEY_NONE) {
        switch (k) {
            case 'q': case 'Q':
                L->quit = true;
                break;
            case ' ':
                if (L->o.view != VIEW_LEVEL) L->paused = !L->paused;
                break;
            case 'h': case 'H':
                if (L->o.view == VIEW_SPECTRUM) {
                    L->o.hold = !L->o.hold;
                    if (L->avg) memcpy(L->hold, L->avg, L->o.size * sizeof(double));
                    set_msg(L, L->o.hold ? "max hold on" : "max hold off", 0);
                }
                break;
            case 'r': case 'R':
                L->scale_set = false;
                if (L->avg) memcpy(L->hold, L->avg, L->o.size * sizeof(double));
                break;
            case KEY_LEFT: case KEY_RIGHT: case ',': case '.':
                if (dev && L->o.view != VIEW_LEVEL) {
                    double step = L->rate / 10, f = (double)L->freq + ((k == KEY_LEFT || k == ',') ? -step : step);
                    if (f > 0 && stasdr_set_frequency(L->src.dev, L->src.ch, (stasdr_frequency)llround(f)) == 0) {
                        L->freq = (uint64_t)llround(f);
                        L->have_avg = false;
                        L->nacc = 0;
                        memset(L->acc, 0, L->o.size * sizeof(double));
                        set_msg(L, "tuned to %.3f MHz", f / 1e6);
                    } else {
                        set_msg(L, "cannot tune to %.3f MHz", f / 1e6);
                    }
                }
                break;
            case KEY_UP: case '+': case '=':
                if (dev) change_gain(L, 3);
                break;
            case KEY_DOWN: case '-': case '_':
                if (dev) change_gain(L, -3);
                break;
            case 'a': case 'A':
                if (dev) {
                    if (L->agc) {
                        change_gain(L, 0);
                    } else if (stasdr_set_gain_mode(L->src.dev, L->src.ch, STASDR_GAIN_DEFAULT) == 0) {
                        L->agc = true;
                        set_msg(L, "automatic gain (AGC)", 0);
                    }
                }
                break;
            default:
                break;
        }
    }
}

static int live_run(struct live *L)
{
    const unsigned n = L->o.size;
    const bool file = L->o.file != NULL;
    const double dt = 1.0 / L->o.fps;
    unsigned chunk, budget;
    uint64_t per_frame, in_frame = 0;
    int16_t *iq;
    double next;

    chunk = L->o.view == VIEW_LEVEL ? 16384 : n >= 16384 ? n : 16384 / n * n;
    /* at most 256 k samples of FFTs per update: enough to average, light enough for a Raspberry Pi */
    budget = n >= 262144 ? 1 : 262144 / n;
    per_frame = (uint64_t)(L->rate / L->o.fps);
    if (per_frame < n) per_frame = n;
    iq = malloc((size_t)chunk * 2 * sizeof(int16_t));
    if (iq == NULL) {
        fprintf(stderr, "sta-cli: out of memory\n");
        return 1;
    }

    next = now_seconds() + dt;
    while (!g_stop && !L->quit) {
        long got;
        unsigned want = chunk;
        if (file) {
            if (L->paused) {
                handle_keys(L);
                render_status(L);
                sleep_ms(50);
                continue;
            }
            if (per_frame - in_frame < want) want = (unsigned)(per_frame - in_frame);
            if (want < n && L->o.view != VIEW_LEVEL) want = n;
        }
        got = source_read(&L->src, iq, want);
        if (got < 0) {
            L->err = (int)got;
            break;
        }
        if (got == 0) {
            if (frame_ready(L)) frame(L);
            else if (L->frames == 0) L->err = -2000; /* shorter than one FFT */
            break;
        }
        if (!L->paused) process(L, iq, (unsigned)got, budget);
        in_frame += (uint64_t)got;
        if (file ? in_frame >= per_frame : now_seconds() >= next) {
            double now;
            if (L->paused) {
                render_status(L);
            } else if (frame_ready(L)) {
                frame(L);
                if (L->o.frames && L->frames >= L->o.frames) break;
            }
            in_frame = 0;
            handle_keys(L);
            now = now_seconds();
            if (file && L->t.tty && next > now) sleep_ms((unsigned)((next - now) * 1000));
            next += dt;
            if (next < now) next = now + dt;
        }
    }
    free(iq);
    return L->err != 0;
}

static int live_main(int argc, char **argv, enum view view)
{
    struct live L;
    int ret;
    size_t bytes;

    memset(&L, 0, sizeof(L));
    if ((ret = parse_live(argc, argv, view, &L.o)) != 0) return ret;
    term_init(&L.t, L.o.ascii);
    L.freq = L.o.freq;
    L.gain = L.o.gain;
    L.agc = !L.o.gain_set;
    if (view != VIEW_LEVEL) {
        bytes = L.o.size * sizeof(double);
        if (fft_init(&L.fft, L.o.size) != 0 || !(L.acc = calloc(1, bytes)) || !(L.avg = calloc(1, bytes)) ||
            !(L.hold = calloc(1, bytes))) {
            fprintf(stderr, "sta-cli: out of memory\n");
            ret = 1;
            goto out;
        }
    }
    if (source_open(&L.src, &L.o, &L.rate) != 0) {
        ret = 1;
        goto out;
    }
    /* a recording plays in a loop on screen; to a file or pipe it plays once */
    L.src.loop = L.o.file != NULL && L.t.tty && L.o.frames == 0;

    term_enter(&L.t, view != VIEW_LEVEL && L.t.vt);
    ret = live_run(&L);
    term_leave(&L.t);

    if (L.err == -2000) {
        fprintf(stderr, "sta-cli: %s holds fewer than %u samples (one FFT)\n", L.o.file, L.o.size);
    } else if (L.err == -1000) {
        fprintf(stderr, "sta-cli: cannot read %s: %s\n", L.o.file, strerror(errno));
    } else if (L.err != 0) {
        fail("receive", L.err);
    }
    if (view == VIEW_LEVEL) {
        if (L.t.tty && L.frames > 0) printf("\n");
        if (L.clipped_total) printf("%" PRIu64 " samples clipped: lower the gain.\n", L.clipped_total);
    } else if (L.frames > 0 && L.t.vt) {
        char a[32];
        fmt_freq(a, sizeof(a), L.peak_hz);
        printf("Peak %s, %.1f dBFS. Noise floor %.1f dBFS per %.0f Hz bin.\n", a, L.peak_db, L.floor_db,
               L.rate / L.o.size);
    }
    if (L.src.overruns) {
        fprintf(stderr, "Samples were dropped %" PRIu64 " times (the USB link or the computer did not keep up). "
                        "Connect the module directly to the computer, not through a hub or dock, "
                        "or lower the sample rate.\n", L.src.overruns);
    }
out:
    source_close(&L.src);
    fft_free(&L.fft);
    free(L.acc);
    free(L.avg);
    free(L.hold);
    free(L.col);
    free(L.colhold);
    sb_free(&L.sb);
    return ret;
}

int cmd_fft(int argc, char **argv)
{
    return live_main(argc, argv, VIEW_SPECTRUM);
}

int cmd_waterfall(int argc, char **argv)
{
    return live_main(argc, argv, VIEW_WATERFALL);
}

int cmd_level(int argc, char **argv)
{
    return live_main(argc, argv, VIEW_LEVEL);
}

/* ------------------------------------------------------------------ tone */

int cmd_tone(int argc, char **argv)
{
    uint64_t freq = 0, rate = 1000000, bw = 0, sent = 0, total;
    double offset = 100e3, amp = 0.5, seconds = 0, actual_rate = 0, actual_bw = 0, d;
    double zr, zi, wr, wi, last = 0, start;
    int gain = 10, i, status, ret = 1;
    unsigned channels = 1, nch, ch;
    const unsigned block = 16384;
    int16_t *buf = NULL;
    struct stasdr *dev = NULL;
    struct term t;
    bool quit = false;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
#define NEED_VALUE() do { if (v == NULL) { fprintf(stderr, "sta-cli: %s needs a value\n", a); return 2; } i++; } while (0)
        if (!strcmp(a, "-f") || !strcmp(a, "--freq")) {
            NEED_VALUE();
            if (!parse_freq(v, &freq)) return 2;
        } else if (!strcmp(a, "-r") || !strcmp(a, "--rate")) {
            NEED_VALUE();
            if (!parse_rate(v, &rate)) goto bad;
        } else if (!strcmp(a, "-b") || !strcmp(a, "--bandwidth")) {
            NEED_VALUE();
            if (!parse_u64(v, &bw)) goto bad;
        } else if (!strcmp(a, "-g") || !strcmp(a, "--gain")) {
            NEED_VALUE();
            if (!parse_value(v, &d)) goto bad;
            gain = (int)lround(d);
        } else if (!strcmp(a, "-c") || !strcmp(a, "--channel")) {
            NEED_VALUE();
            if (!parse_channels(v, &channels)) goto bad;
        } else if (!strcmp(a, "--offset")) {
            NEED_VALUE();
            if (!parse_value(v, &offset)) goto bad;
        } else if (!strcmp(a, "--amplitude")) {
            NEED_VALUE();
            if (!parse_value(v, &amp) || amp <= 0 || amp > 1) goto bad;
        } else if (!strcmp(a, "--seconds")) {
            NEED_VALUE();
            if (!parse_value(v, &seconds) || seconds < 0) goto bad;
        } else {
            fprintf(stderr, "sta-cli: unknown option %s (see 'sta-cli help tone')\n", a);
            return 2;
        }
        continue;
bad:
        fprintf(stderr, "sta-cli: invalid value for %s: %s\n", a, v ? v : "");
        return 2;
#undef NEED_VALUE
    }
    if (freq == 0) {
        fprintf(stderr, "sta-cli: tone needs -f <frequency>\n");
        return 2;
    }
    if (bw == 0) bw = rate * 8 / 10;
    if (fabs(offset) >= bw / 2.0) {
        fprintf(stderr, "sta-cli: --offset must be inside the bandwidth (less than %.0f Hz either way)\n", bw / 2.0);
        return 2;
    }
    nch = channels == 3 ? 2 : 1;

    if (open_device(&dev) != 0) return 1;
    for (ch = 0; ch < 2; ch++) {
        if (!(channels & (1u << ch))) continue;
        if (tune_channel(dev, STASDR_CHANNEL_TX(ch), freq, rate, bw, true, gain, &actual_rate, &actual_bw) != 0) goto out;
        fprintf(stderr, "TX%u  %.6f MHz, %.6f MSPS, %.3f MHz bandwidth, gain %d dB\n", ch + 1, freq / 1e6,
                actual_rate / 1e6, actual_bw / 1e6, gain);
    }
    status = stasdr_sync_config(dev, nch == 2 ? STASDR_TX_X2 : STASDR_TX_X1, STASDR_FORMAT_SC16_Q11, 32, 16384, 16, 3500);
    if (status != 0) { fail("stream setup", status); goto out; }
    buf = calloc((size_t)block * 2 * nch, sizeof(int16_t));
    if (buf == NULL) { fprintf(stderr, "sta-cli: out of memory\n"); goto out; }
    for (ch = 0; ch < 2; ch++) {
        if ((channels & (1u << ch)) && (status = stasdr_enable_module(dev, STASDR_CHANNEL_TX(ch), true)) != 0) {
            fail("enable TX", status);
            goto stop;
        }
    }

    term_init(&t, false);
    term_enter(&t, false);
    printf("Transmitting a tone at %.6f MHz (carrier %+.3f kHz), amplitude %.2f.%s\n", (freq + offset) / 1e6,
           offset / 1e3, amp, t.keys ? " Press q or Ctrl-C to stop." : " Ctrl-C stops.");
    fflush(stdout);

    /* The tone is a phasor rotated by a fixed step per sample, renormalised every block. */
    total = (uint64_t)(seconds * actual_rate);
    wr = cos(TWO_PI * offset / actual_rate);
    wi = sin(TWO_PI * offset / actual_rate);
    zr = amp;
    zi = 0;
    start = now_seconds();
    while (!g_stop && !quit && (total == 0 || sent < total)) {
        unsigned m = block, s;
        double mag;
        int k;
        if (total && total - sent < m) m = (unsigned)(total - sent);
        for (s = 0; s < m; s++) {
            int16_t vi = (int16_t)lround(zr * 2047), vq = (int16_t)lround(zi * 2047);
            double nr = zr * wr - zi * wi;
            zi = zr * wi + zi * wr;
            zr = nr;
            for (ch = 0; ch < nch; ch++) {
                buf[2 * (s * nch + ch)] = vi;
                buf[2 * (s * nch + ch) + 1] = vq;
            }
        }
        mag = sqrt(zr * zr + zi * zi);
        zr *= amp / mag;
        zi *= amp / mag;
        status = stasdr_sync_tx(dev, buf, m * nch, NULL, 5000);
        if (status != 0) {
            term_leave(&t);
            fail("transmit", status);
            goto stop;
        }
        sent += m;
        while ((k = term_key(&t)) != KEY_NONE) {
            if (k == 'q' || k == 'Q') quit = true;
        }
        if (t.tty && now_seconds() - last >= 0.5) {
            last = now_seconds();
            printf("\r  %.1f s%s", last - start, t.vt ? "\x1b[K" : "");
            fflush(stdout);
        }
    }
    term_leave(&t);
    /* end with silence so the DAC does not hold the last sample */
    memset(buf, 0, (size_t)block * 2 * nch * sizeof(int16_t));
    stasdr_sync_tx(dev, buf, block * nch, NULL, 5000);
    printf("%sSent %.1f s of tone.\n", t.tty ? "\r" : "", sent / actual_rate);
    ret = 0;
stop:
    for (ch = 0; ch < 2; ch++) {
        if (channels & (1u << ch)) stasdr_enable_module(dev, STASDR_CHANNEL_TX(ch), false);
    }
out:
    free(buf);
    stasdr_close(dev);
    return ret;
}
