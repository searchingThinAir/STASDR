/*
 * sta-cli: declarations shared by the sta-cli source files.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#ifndef STA_CLI_COMMON_H
#define STA_CLI_COMMON_H

#include <libstasdr.h>

#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#ifndef STA_SDK_VERSION
#define STA_SDK_VERSION "dev"
#endif

extern volatile sig_atomic_t g_stop; /* set by Ctrl-C */
extern const char *g_device;          /* -d: device identifier, NULL = the first module */

void sleep_ms(unsigned int ms);
double now_seconds(void);             /* monotonic clock */
int fail(const char *what, int status);
bool parse_value(const char *s, double *out);
bool parse_u64(const char *s, uint64_t *out);
bool freq_any(const char *s, double *hz);       /* a plain 70..6000 is MHz */
bool freq_value(const char *s, double *hz);     /* the same, within 70 MHz to 6 GHz */
bool parse_freq(const char *s, uint64_t *out);  /* the same, with a message when it fails */
bool parse_rate(const char *s, uint64_t *out);  /* a plain number up to 61.44 is MSPS */
bool parse_channels(const char *s, unsigned *mask);
int open_device(struct stasdr **dev);
FILE *binary_stdout(void);
/* Ctrl-C stops the running command (on) or ends sta-cli (off). */
void catch_ctrl_c(bool on);
/* Run one command, as on the command line: argv[0] is the command name. */
int run_command(int argc, char **argv);

/* live.c: live views and the test tone */
int cmd_fft(int argc, char **argv);
int cmd_waterfall(int argc, char **argv);
int cmd_level(int argc, char **argv);
int cmd_tone(int argc, char **argv);

/* menu.c */
int cmd_menu(int argc, char **argv);
int cmd_update(int argc, char **argv);
bool update_available(char *version, size_t cap); /* the menu's once-a-day check for a newer release */

#endif
