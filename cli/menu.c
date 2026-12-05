/*
 * sta-cli: the interactive menu (sta-cli with no command in a terminal, or sta-cli menu).
 *
 * Each entry asks for a few values and runs the matching sta-cli command, showing the
 * command line so it can be reused in scripts.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#include "common.h"
#include "term.h"

#include <stdlib.h>
#include <string.h>

enum ask_kind { ASK_TEXT, ASK_NUMBER, ASK_GAIN, ASK_FREQ, ASK_RATE };

/* Values asked for, kept between entries so the next run starts from the last one. */
static struct {
    char freq[32], rate[32], gain[16];
    char rec_seconds[16], rec_file[256];
    char tx_freq[32], tx_gain[16], tx_offset[32];
} v = { "100M", "10M", "agc", "1", "capture.sc16", "2.45G", "10", "100k" };

static bool read_line(char *buf, size_t cap)
{
    size_t n, s = 0;
    if (fgets(buf, (int)cap, stdin) == NULL) return false;
    n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ' || buf[n - 1] == '\t')) {
        buf[--n] = '\0';
    }
    while (buf[s] == ' ' || buf[s] == '\t') s++;
    if (s) memmove(buf, buf + s, n - s + 1);
    return true;
}

static bool is_agc(const char *s)
{
    return (s[0] == 'a' || s[0] == 'A') && (s[1] == 'g' || s[1] == 'G') && (s[2] == 'c' || s[2] == 'C') && !s[3];
}

/* Ask for a value; Enter keeps the one in brackets. False at the end of input. */
static bool ask(const char *question, char *val, size_t cap, enum ask_kind kind)
{
    char line[256];
    for (;;) {
        double d;
        printf("  %s [%s]: ", question, val);
        fflush(stdout);
        if (!read_line(line, sizeof(line))) return false;
        if (line[0] == '\0') return true;
        if (kind == ASK_NUMBER && !parse_value(line, &d)) {
            printf("  Enter a number; k, M and G work, e.g. 100k\n");
            continue;
        }
        if (kind == ASK_FREQ || kind == ASK_RATE) {
            double plain;
            uint64_t r;
            bool ok = kind == ASK_FREQ ? freq_value(line, &d) : parse_rate(line, &r);
            if (kind == ASK_RATE) d = (double)r;
            if (!ok) {
                printf(kind == ASK_FREQ ? "  Enter 70M to 6G, e.g. 2.437G or 2437M\n"
                                        : "  Enter a sample rate, e.g. 20M\n");
                continue;
            }
            /* a plain number taken as MHz or MSPS: store it with its unit, so the command shown is exact */
            if (parse_value(line, &plain) && plain != d) {
                snprintf(val, cap, "%sM", line);
                return true;
            }
        }
        if (kind == ASK_GAIN && !is_agc(line) && !parse_value(line, &d)) {
            printf("  Enter a gain in dB, or agc\n");
            continue;
        }
        snprintf(val, cap, "%s", is_agc(line) ? "agc" : line);
        return true;
    }
}

static bool yes(const char *question)
{
    char line[16];
    printf("  %s [y/N]: ", question);
    fflush(stdout);
    return read_line(line, sizeof(line)) && (line[0] == 'y' || line[0] == 'Y');
}

static void run(const struct term *t, char **args, int n)
{
    struct sbuf b = { 0 };
    int i;
    sb_puts(&b, "\n  ");
    sb_fg(&b, t, C_DIM);
    sb_puts(&b, "$ sta-cli");
    for (i = 0; i < n; i++) {
        sb_printf(&b, strchr(args[i], ' ') ? " \"%s\"" : " %s", args[i]);
    }
    sb_reset(&b, t);
    sb_puts(&b, "\n\n");
    sb_flush(&b, stdout);
    sb_free(&b);
    args[n] = NULL;
    catch_ctrl_c(true);
    run_command(n, args);
    catch_ctrl_c(false);
    fflush(stdout);
    fflush(stderr);
}

/* -g GAIN or --agc */
static int add_gain(char **args, int n, const char *gain)
{
    if (is_agc(gain)) {
        args[n++] = "--agc";
    } else {
        args[n++] = "-g";
        args[n++] = (char *)gain;
    }
    return n;
}

static char g_newer[32]; /* a newer release, from the once-a-day check */

static void show(const struct term *t)
{
    static const struct {
        const char *key, *label, *cmd;
    } items[] = {
        { "1", "Find modules", "probe" },
        { "2", "Module information", "info" },
        { "3", "Spectrum (FFT)", "fft" },
        { "4", "Waterfall", "waterfall" },
        { "5", "Signal level", "level" },
        { "6", "Record I/Q to a file", "rx" },
        { "7", "Transmit a test tone", "tone" },
        { "8", "Reference clock", "clock" },
        { "9", "All commands", "help" },
        { "u", "Update the SDK", "update" },
        { "q", "Quit", NULL },
    };
    struct sbuf b = { 0 };
    struct stasdr_devinfo *list = NULL;
    size_t i;
    int n;

    if (t->vt) sb_puts(&b, "\x1b[2J\x1b[H");
    sb_puts(&b, "\n  ");
    sb_fg(&b, t, C_OLIVE);
    sb_puts(&b, "STA-SDR");
    sb_fg(&b, t, C_DIM);
    sb_printf(&b, "  %s  sta-cli %s\n\n", t->utf8 ? "·" : "-", STA_SDK_VERSION);
    sb_puts(&b, "  Module   ");
    sb_reset(&b, t);
    n = stasdr_get_device_list(&list);
    if (n > 0) {
        sb_printf(&b, "%s, serial %s", list[0].product[0] ? list[0].product : "STA-SDR", list[0].serial);
        if (n > 1) sb_printf(&b, " (and %d more)", n - 1);
        stasdr_free_device_list(list);
    } else {
        sb_puts(&b, "none found. Connect the module, then choose 1.");
    }
    if (g_device != NULL) sb_printf(&b, "\n  Using    %s", g_device);
    if (g_newer[0]) {
        sb_fg(&b, t, C_DIM);
        sb_puts(&b, "\n  Update   ");
        sb_reset(&b, t);
        sb_printf(&b, "STA SDK %s is out. Choose u to install it.", g_newer);
    }
    sb_puts(&b, "\n\n");
    for (i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
        sb_puts(&b, "   ");
        sb_fg(&b, t, C_OLIVE);
        sb_puts(&b, items[i].key);
        sb_fg(&b, t, C_TEXT);
        if (items[i].cmd) {
            sb_printf(&b, "  %-24s", items[i].label);
            sb_fg(&b, t, C_DIM);
            sb_printf(&b, "sta-cli %s", items[i].cmd);
        } else {
            sb_printf(&b, "  %s", items[i].label);
        }
        sb_reset(&b, t);
        sb_puts(&b, "\n");
    }
    sb_puts(&b, "\n  Choose: ");
    sb_flush(&b, stdout);
    sb_free(&b);
}

int cmd_menu(int argc, char **argv)
{
    struct term t;
    char line[64], samples[32];
    char *args[24];
    (void)argc;
    (void)argv;

    term_init(&t, false);
    if (!update_available(g_newer, sizeof(g_newer))) g_newer[0] = '\0';
    for (;;) {
        int n = 0;
        double rate, secs;
        bool waited = false;

        show(&t);
        if (!read_line(line, sizeof(line))) break;
        if (line[0] == 'q' || line[0] == 'Q') break;
        printf("\n");
        switch (line[0]) {
            case '1':
                args[n++] = "probe";
                run(&t, args, n);
                break;
            case '2':
                args[n++] = "info";
                run(&t, args, n);
                break;
            case '3': case '4': case '5':
                if (!ask("Centre frequency, e.g. 2.437G", v.freq, sizeof(v.freq), ASK_FREQ) ||
                    !ask("Sample rate", v.rate, sizeof(v.rate), ASK_RATE) ||
                    !ask("Gain in dB, or agc", v.gain, sizeof(v.gain), ASK_GAIN)) {
                    return 0;
                }
                args[n++] = line[0] == '3' ? "fft" : line[0] == '4' ? "waterfall" : "level";
                args[n++] = "-f";
                args[n++] = v.freq;
                args[n++] = "-r";
                args[n++] = v.rate;
                n = add_gain(args, n, v.gain);
                run(&t, args, n);
                break;
            case '6':
                if (!ask("Centre frequency, e.g. 2.437G", v.freq, sizeof(v.freq), ASK_FREQ) ||
                    !ask("Sample rate", v.rate, sizeof(v.rate), ASK_RATE) ||
                    !ask("Gain in dB, or agc", v.gain, sizeof(v.gain), ASK_GAIN) ||
                    !ask("Seconds", v.rec_seconds, sizeof(v.rec_seconds), ASK_NUMBER) ||
                    !ask("File", v.rec_file, sizeof(v.rec_file), ASK_TEXT)) {
                    return 0;
                }
                parse_value(v.rate, &rate);
                parse_value(v.rec_seconds, &secs);
                snprintf(samples, sizeof(samples), "%.0f", rate * secs);
                args[n++] = "rx";
                args[n++] = "-f";
                args[n++] = v.freq;
                args[n++] = "-r";
                args[n++] = v.rate;
                n = add_gain(args, n, v.gain);
                args[n++] = "-n";
                args[n++] = samples;
                args[n++] = "-o";
                args[n++] = v.rec_file;
                run(&t, args, n);
                printf("\n  Look at it:  sta-cli fft -i %s -r %s\n", v.rec_file, v.rate);
                break;
            case '7':
                printf("  The module will transmit. Connect an antenna made for the frequency, or a cable with\n"
                       "  an attenuator, and use a frequency you are allowed to transmit on.\n\n");
                if (!ask("Tone frequency, e.g. 2.45G", v.tx_freq, sizeof(v.tx_freq), ASK_FREQ) ||
                    !ask("TX gain in dB (60 is about 0 dBm)", v.tx_gain, sizeof(v.tx_gain), ASK_NUMBER) ||
                    !ask("Offset from the carrier", v.tx_offset, sizeof(v.tx_offset), ASK_NUMBER)) {
                    return 0;
                }
                if (!yes("Transmit now?")) {
                    waited = true;
                    break;
                }
                args[n++] = "tone";
                args[n++] = "-f";
                args[n++] = v.tx_freq;
                args[n++] = "-g";
                args[n++] = v.tx_gain;
                args[n++] = "--offset";
                args[n++] = v.tx_offset;
                run(&t, args, n);
                break;
            case '8':
                args[n++] = "clock";
                run(&t, args, n);
                printf("\n  To lock to a 10 MHz reference on REF IN:  sta-cli clock --ref 10M\n");
                break;
            case 'u': case 'U':
                args[n++] = "update";
                run(&t, args, n);
                g_newer[0] = '\0'; /* installed, or the reason it wasn't is on screen */
                break;
            case '9': case 'h': case 'H': case '?':
                args[n++] = "help";
                run(&t, args, n);
                break;
            default:
                waited = true; /* not a choice: show the menu again */
                break;
        }
        if (!waited) {
            printf("\n  Press Enter for the menu ");
            fflush(stdout);
            if (!read_line(line, sizeof(line))) break;
        }
    }
    printf("\n");
    return 0;
}
