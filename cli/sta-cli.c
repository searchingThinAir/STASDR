/*
 * sta-cli: command-line tool for the STA-SDR module.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 *
 * Written for the STA SDK from scratch against the public libstasdr API
 * (libstasdr.h). It contains no code from any other command-line tool.
 */
#include "common.h"
#include "term.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

volatile sig_atomic_t g_stop = 0;
const char *g_device = NULL;

static void on_signal(int sig)
{
    (void)sig;
    g_stop = 1;
}

void catch_ctrl_c(bool on)
{
    g_stop = 0;
    signal(SIGINT, on ? on_signal : SIG_DFL);
    signal(SIGTERM, on ? on_signal : SIG_DFL);
}

/* ------------------------------------------------------------------ helpers */

void sleep_ms(unsigned int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
#endif
}

double now_seconds(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + ts.tv_nsec * 1e-9;
#endif
}

/* Samples written to stdout must not go through text-mode newline translation. */
FILE *binary_stdout(void)
{
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    return stdout;
}

int fail(const char *what, int status)
{
    fprintf(stderr, "sta-cli: %s: %s\n", what, stasdr_strerror(status));
    return 1;
}

/* "915M", "2.437G", "10k", "1e6" -> value. Returns false if not a number. */
bool parse_value(const char *s, double *out)
{
    char *end = NULL;
    double v;

    if (s == NULL || *s == '\0') {
        return false;
    }
    errno = 0;
    v = strtod(s, &end);
    if (errno != 0 || end == s) {
        return false;
    }
    switch (*end) {
        case 'k': case 'K': v *= 1e3; end++; break;
        case 'M':           v *= 1e6; end++; break;
        case 'G': case 'g': v *= 1e9; end++; break;
        default: break;
    }
    if (*end != '\0') {
        return false;
    }
    *out = v;
    return true;
}

bool parse_u64(const char *s, uint64_t *out)
{
    double v;
    if (!parse_value(s, &v) || v < 0 || v > 1.8e19) {
        return false;
    }
    *out = (uint64_t)llround(v);
    return true;
}

static bool has_unit(const char *s)
{
    size_t n = s != NULL ? strlen(s) : 0;
    return n > 0 && strchr("kKMGg", s[n - 1]) != NULL;
}

/* A frequency in Hz: 2.437G, 2437M or 2437000000. A plain number from 70 to 6000 means MHz:
 * in Hz it would be far below the radio's range. */
bool freq_any(const char *s, double *hz)
{
    double v;
    if (!parse_value(s, &v) || v < 0) return false;
    if (!has_unit(s) && v >= 70 && v <= 6000) v *= 1e6;
    *hz = v;
    return true;
}

/* As freq_any(), within the radio's range, 70 MHz to 6 GHz. */
bool freq_value(const char *s, double *hz)
{
    return freq_any(s, hz) && *hz >= 70e6 && *hz <= 6e9;
}

/* -f: as freq_value(), with a message that says what to write. */
bool parse_freq(const char *s, uint64_t *out)
{
    double v;
    if (!freq_value(s, &v)) {
        fprintf(stderr, "sta-cli: frequency %s is outside the radio's range, 70 MHz to 6 GHz. "
                        "Write it as 2.437G, 2437M or 2437000000.\n", s != NULL ? s : "");
        return false;
    }
    *out = (uint64_t)llround(v);
    return true;
}

/* A sample rate in samples per second: 20M, 20e6 or 20000000. A plain number up to 61.44 means MSPS. */
bool parse_rate(const char *s, uint64_t *out)
{
    double v;
    if (!parse_value(s, &v) || v <= 0 || v > 1e10) return false;
    if (!has_unit(s) && v <= 61.44) v *= 1e6;
    *out = (uint64_t)llround(v);
    return true;
}

static const char *speed_name(stasdr_dev_speed speed)
{
    switch (speed) {
        case STASDR_DEVICE_SPEED_SUPER: return "SuperSpeed (USB 3)";
        case STASDR_DEVICE_SPEED_HIGH:  return "Hi-Speed (USB 2)";
        default:                        return "unknown";
    }
}

int open_device(struct stasdr **dev)
{
    int status = stasdr_open(dev, g_device);
    if (status != 0) {
        fprintf(stderr, "sta-cli: cannot open %s: %s\n", g_device ? g_device : "an STA-SDR module",
                stasdr_strerror(status));
        if (status == STASDR_ERR_NODEV) {
            fprintf(stderr, "         Is the module connected? Run 'sta-cli probe'.\n");
        }
    }
    return status;
}

/* "1", "2" or "1,2" (RX1/RX2 or TX1/TX2) -> channel mask */
bool parse_channels(const char *s, unsigned *mask)
{
    if (strcmp(s, "1") == 0) {
        *mask = 1;
    } else if (strcmp(s, "2") == 0) {
        *mask = 2;
    } else if (strcmp(s, "1,2") == 0 || strcmp(s, "2,1") == 0 || strcmp(s, "both") == 0) {
        *mask = 3;
    } else {
        return false;
    }
    return true;
}

/* ------------------------------------------------------------------ commands */

static int cmd_probe(int argc, char **argv)
{
    struct stasdr_devinfo *list = NULL;
    struct stasdr_devinfo *boot = NULL;
    int n, nboot, i;
    (void)argc; (void)argv;

    n = stasdr_get_device_list(&list);
    if (n < 0 && n != STASDR_ERR_NODEV) {
        return fail("probe", n);
    }
    for (i = 0; i < n; i++) {
        printf("%s%s\n", i ? "\n" : "", list[i].product[0] ? list[i].product : "STA-SDR");
        printf("  serial      %s\n", list[i].serial);
        printf("  usb         bus %u, address %u (%s)\n", list[i].usb_bus, list[i].usb_addr,
               stasdr_backend_str(list[i].backend));
        printf("  open with   -d \"*:serial=%s\"\n", list[i].serial);
    }
    if (n > 0) {
        stasdr_free_device_list(list);
    }

    nboot = stasdr_get_bootloader_list(&boot);
    for (i = 0; i < nboot; i++) {
        printf("%sModule waiting for firmware (FX3 bootloader)\n", (n > 0 || i) ? "\n" : "");
        printf("  usb         bus %u, address %u\n", boot[i].usb_bus, boot[i].usb_addr);
        printf("  recover     sta-cli recover <firmware.img>\n");
    }
    if (nboot > 0) {
        stasdr_free_device_list(boot);
    }

    if (n <= 0 && nboot <= 0) {
        fprintf(stderr, "No STA-SDR module found.\n");
        return 1;
    }
    return 0;
}

static int cmd_info(int argc, char **argv)
{
    struct stasdr *dev = NULL;
    struct stasdr_devinfo info;
    struct stasdr_version fw, fpga, lib;
    stasdr_fpga_size size = STASDR_FPGA_UNKNOWN;
    stasdr_fpga_source source = STASDR_FPGA_SOURCE_UNKNOWN;
    float temp = 0;
    int configured;
    (void)argc; (void)argv;

    if (open_device(&dev) != 0) {
        return 1;
    }
    stasdr_get_devinfo(dev, &info);
    stasdr_version(&lib);
    configured = stasdr_is_fpga_configured(dev);
    stasdr_get_fpga_size(dev, &size);

    printf("Board         %s\n", info.product[0] ? info.product : "STA-SDR");
    printf("Serial        %s\n", info.serial);
    printf("USB speed     %s\n", speed_name(stasdr_device_speed(dev)));
    printf("USB           bus %u, address %u\n", info.usb_bus, info.usb_addr);
    if (stasdr_fw_version(dev, &fw) == 0) {
        printf("Firmware      %u.%u.%u\n", fw.major, fw.minor, fw.patch);
    }
    printf("FPGA          %d kLE, ", (int)size);
    if (configured > 0) {
        if (stasdr_fpga_version(dev, &fpga) == 0) {
            printf("image %u.%u.%u", fpga.major, fpga.minor, fpga.patch);
        }
        if (stasdr_get_fpga_source(dev, &source) == 0) {
            printf(source == STASDR_FPGA_SOURCE_FLASH ? " (loaded from flash)" :
                   source == STASDR_FPGA_SOURCE_HOST  ? " (loaded by the host)" : "");
        }
        printf("\n");
        if (stasdr_get_rfic_temperature(dev, &temp) == 0) {
            printf("Transceiver   %.1f °C\n", temp);
        }
    } else {
        printf("not configured\n");
    }
    printf("SDK           %s (libstasdr %u.%u.%u)\n", STA_SDK_VERSION, lib.major, lib.minor, lib.patch);

    stasdr_close(dev);
    return 0;
}

static int cmd_version(int argc, char **argv)
{
    struct stasdr_version lib;
    (void)argc; (void)argv;
    stasdr_version(&lib);
    printf("sta-cli %s, libstasdr %u.%u.%u\n", STA_SDK_VERSION, lib.major, lib.minor, lib.patch);
    return 0;
}

static int cmd_image(int argc, char **argv, const char *what)
{
    struct stasdr *dev = NULL;
    int status;
    bool erase = argc == 2 && strcmp(argv[1], "--erase") == 0;

    if (argc != 2) {
        fprintf(stderr, "usage: sta-cli %s <file>%s\n", what,
                strcmp(what, "flash-fpga") == 0 ? " | --erase" : "");
        return 2;
    }
    if (open_device(&dev) != 0) {
        return 1;
    }
    if (strcmp(what, "flash-firmware") == 0) {
        printf("Writing firmware %s ... keep the module connected.\n", argv[1]);
        status = stasdr_flash_firmware(dev, argv[1]);
        if (status == 0) {
            printf("Done. Disconnect and reconnect the module (or power-cycle the carrier) to start it.\n");
        }
    } else if (strcmp(what, "load-fpga") == 0) {
        printf("Loading FPGA image %s (until power-off) ...\n", argv[1]);
        status = stasdr_load_fpga(dev, argv[1]);
        if (status == 0) {
            printf("Done.\n");
        }
    } else if (erase) {
        printf("Erasing the stored FPGA image ...\n");
        status = stasdr_erase_stored_fpga(dev);
        if (status == 0) {
            printf("Done. The SDK now loads sta-sdr-fpga.rbf from its images directory when it opens the module.\n");
        }
    } else {
        printf("Storing FPGA image %s for standalone boot ... keep the module connected.\n", argv[1]);
        status = stasdr_flash_fpga(dev, argv[1]);
        if (status == 0) {
            printf("Done. The module loads this image at every power-up.\n");
        }
    }
    stasdr_close(dev);
    return status == 0 ? 0 : fail(what, status);
}

static int cmd_recover(int argc, char **argv)
{
    struct stasdr_devinfo *boot = NULL;
    int n, status;

    if (argc != 2) {
        fprintf(stderr, "usage: sta-cli recover <firmware.img>\n");
        return 2;
    }
    n = stasdr_get_bootloader_list(&boot);
    if (n <= 0) {
        fprintf(stderr, "No module is waiting in the FX3 bootloader.\n");
        return 1;
    }
    printf("Loading %s into the module at bus %u, address %u (RAM only) ...\n", argv[1],
           boot[0].usb_bus, boot[0].usb_addr);
    status = stasdr_load_fw_from_bootloader(NULL, boot[0].backend, boot[0].usb_bus, boot[0].usb_addr,
                                            argv[1]);
    stasdr_free_device_list(boot);
    if (status != 0) {
        return fail("recover", status);
    }
    printf("Done. Now write it to flash: sta-cli flash-firmware %s\n", argv[1]);
    return 0;
}

struct radio_opts {
    uint64_t freq;
    uint64_t rate;
    uint64_t bw;        /* 0: 80% of the rate */
    int gain;
    bool gain_set;
    bool agc;
    unsigned channels;  /* bit 0: channel 1, bit 1: channel 2 */
    uint64_t count;     /* rx: samples per channel; 0 = until Ctrl-C */
    long repeat;        /* tx: 0 = until Ctrl-C */
    const char *file;
    bool cf32;
};

static int parse_radio(int argc, char **argv, bool rx, struct radio_opts *o)
{
    int i;
    memset(o, 0, sizeof(*o));
    o->channels = 1;
    o->repeat = 1;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        double d;
#define NEED_VALUE() do { if (v == NULL) { fprintf(stderr, "sta-cli: %s needs a value\n", a); return 2; } i++; } while (0)
        if (!strcmp(a, "-f") || !strcmp(a, "--freq")) {
            NEED_VALUE();
            if (!parse_freq(v, &o->freq)) return 2;
        } else if (!strcmp(a, "-r") || !strcmp(a, "--rate")) {
            NEED_VALUE();
            if (!parse_rate(v, &o->rate)) goto bad;
        } else if (!strcmp(a, "-b") || !strcmp(a, "--bandwidth")) {
            NEED_VALUE();
            if (!parse_u64(v, &o->bw)) goto bad;
        } else if (!strcmp(a, "-g") || !strcmp(a, "--gain")) {
            NEED_VALUE();
            if (!parse_value(v, &d)) goto bad;
            o->gain = (int)lround(d);
            o->gain_set = true;
        } else if (rx && !strcmp(a, "--agc")) {
            o->agc = true;
        } else if (!strcmp(a, "-c") || !strcmp(a, "--channel")) {
            NEED_VALUE();
            if (!parse_channels(v, &o->channels)) goto bad;
        } else if (rx && (!strcmp(a, "-n") || !strcmp(a, "--samples"))) {
            NEED_VALUE();
            if (!parse_u64(v, &o->count)) goto bad;
        } else if (!rx && !strcmp(a, "--repeat")) {
            NEED_VALUE();
            if (!parse_value(v, &d) || d < 0) goto bad;
            o->repeat = (long)d;
        } else if ((rx && (!strcmp(a, "-o") || !strcmp(a, "--output"))) ||
                   (!rx && (!strcmp(a, "-i") || !strcmp(a, "--input")))) {
            NEED_VALUE();
            o->file = v;
        } else if (!strcmp(a, "--format")) {
            NEED_VALUE();
            if (!strcmp(v, "cf32")) o->cf32 = true;
            else if (strcmp(v, "sc16")) goto bad;
        } else {
            fprintf(stderr, "sta-cli: unknown option %s (see 'sta-cli help %s')\n", a, rx ? "rx" : "tx");
            return 2;
        }
        continue;
bad:
        fprintf(stderr, "sta-cli: invalid value for %s: %s\n", a, v ? v : "");
        return 2;
#undef NEED_VALUE
    }
    if (o->freq == 0 || o->rate == 0 || o->file == NULL) {
        fprintf(stderr, "sta-cli: %s needs -f <frequency>, -r <sample rate> and %s <file>\n",
                rx ? "rx" : "tx", rx ? "-o" : "-i");
        return 2;
    }
    if (o->bw == 0) {
        o->bw = o->rate * 8 / 10;
    }
    return 0;
}

/* Tune and configure the channels in o->channels for one direction. */
static int setup_radio(struct stasdr *dev, const struct radio_opts *o, bool rx, unsigned *rate_out)
{
    unsigned ch;
    int status;
    for (ch = 0; ch < 2; ch++) {
        stasdr_channel c = rx ? STASDR_CHANNEL_RX(ch) : STASDR_CHANNEL_TX(ch);
        stasdr_sample_rate rate;
        stasdr_bandwidth bw;
        if (!(o->channels & (1u << ch))) {
            continue;
        }
        if ((status = stasdr_set_sample_rate(dev, c, (stasdr_sample_rate)o->rate, &rate)) != 0) return fail("sample rate", status);
        if ((status = stasdr_set_bandwidth(dev, c, (stasdr_bandwidth)o->bw, &bw)) != 0) return fail("bandwidth", status);
        if ((status = stasdr_set_frequency(dev, c, o->freq)) != 0) return fail("frequency", status);
        if (rx) {
            status = stasdr_set_gain_mode(dev, c, o->agc ? STASDR_GAIN_DEFAULT : STASDR_GAIN_MGC);
            if (status != 0) return fail("gain mode", status);
        }
        if (o->gain_set && (status = stasdr_set_gain(dev, c, o->gain)) != 0) return fail("gain", status);
        *rate_out = rate;
        fprintf(stderr, "%s%u  %.6f MHz, %.6f MSPS, %.3f MHz bandwidth%s\n", rx ? "RX" : "TX", ch + 1,
                o->freq / 1e6, rate / 1e6, bw / 1e6, o->agc ? ", AGC" : "");
    }
    return 0;
}

static int cmd_rx(int argc, char **argv)
{
    struct radio_opts o;
    struct stasdr *dev = NULL;
    struct stasdr_metadata meta;
    const unsigned block = 32768;   /* samples per read, all channels */
    unsigned nch, rate = 0, ch;
    uint64_t total = 0, want, overruns = 0;
    int16_t *buf = NULL;
    float *fbuf = NULL;
    FILE *out = NULL;
    int status, ret = 1;

    if ((status = parse_radio(argc, argv, true, &o)) != 0) return status;
    nch = o.channels == 3 ? 2 : 1;
    want = o.count * nch;

    if (open_device(&dev) != 0) return 1;
    if (setup_radio(dev, &o, true, &rate) != 0) goto out;

    status = stasdr_sync_config(dev, nch == 2 ? STASDR_RX_X2 : STASDR_RX_X1, STASDR_FORMAT_SC16_Q11_META,
                                32, 16384, 16, 3500);
    if (status != 0) { fail("stream setup", status); goto out; }

    out = strcmp(o.file, "-") == 0 ? binary_stdout() : fopen(o.file, "wb");
    if (out == NULL) { fprintf(stderr, "sta-cli: cannot write %s: %s\n", o.file, strerror(errno)); goto out; }
    buf = malloc(block * 2 * sizeof(int16_t));
    fbuf = o.cf32 ? malloc(block * 2 * sizeof(float)) : NULL;
    if (buf == NULL || (o.cf32 && fbuf == NULL)) { fprintf(stderr, "sta-cli: out of memory\n"); goto out; }

    for (ch = 0; ch < 2; ch++) {
        if ((o.channels & (1u << ch)) && (status = stasdr_enable_module(dev, STASDR_CHANNEL_RX(ch), true)) != 0) {
            fail("enable RX", status); goto out;
        }
    }
    fprintf(stderr, "Receiving to %s%s ... (Ctrl-C stops)\n", o.file, o.count ? "" : " until Ctrl-C");

    while (!g_stop && (want == 0 || total < want)) {
        unsigned n = block;
        if (want && want - total < n) n = (unsigned)(want - total);
        if (nch == 2) n &= ~1u;
        if (n == 0) break;
        memset(&meta, 0, sizeof(meta));
        meta.flags = STASDR_META_FLAG_RX_NOW;
        status = stasdr_sync_rx(dev, buf, n, &meta, 5000);
        if (status != 0) { fail("receive", status); goto stop; }
        if (meta.status & STASDR_META_STATUS_OVERRUN) overruns++;
        n = meta.actual_count;
        if (o.cf32) {
            unsigned i;
            for (i = 0; i < 2 * n; i++) fbuf[i] = buf[i] / 2048.0f;
            if (fwrite(fbuf, sizeof(float) * 2, n, out) != n) goto write_err;
        } else if (fwrite(buf, sizeof(int16_t) * 2, n, out) != n) {
            goto write_err;
        }
        total += n;
    }
    ret = 0;
    goto stop;
write_err:
    fprintf(stderr, "sta-cli: write failed: %s\n", strerror(errno));
stop:
    for (ch = 0; ch < 2; ch++) {
        if (o.channels & (1u << ch)) stasdr_enable_module(dev, STASDR_CHANNEL_RX(ch), false);
    }
    fprintf(stderr, "%" PRIu64 " samples per channel written to %s%s\n", total / nch, o.file,
            overruns ? "" : ", no overruns");
    if (overruns) {
        fprintf(stderr, "WARNING: %" PRIu64 " overruns: samples were dropped. See the developer guide, Troubleshooting.\n", overruns);
    }
out:
    if (out && out != stdout) fclose(out);
    free(buf);
    free(fbuf);
    stasdr_close(dev);
    return ret;
}

static int cmd_tx(int argc, char **argv)
{
    struct radio_opts o;
    struct stasdr *dev = NULL;
    const unsigned block = 32768;
    unsigned nch, rate = 0, ch;
    int16_t *buf = NULL;
    FILE *in = NULL;
    long pass = 0;
    uint64_t sent = 0;        /* samples per channel */
    int status, ret = 1;

    if ((status = parse_radio(argc, argv, false, &o)) != 0) return status;
    if (o.cf32) { fprintf(stderr, "sta-cli: tx reads sc16 files only\n"); return 2; }
    nch = o.channels == 3 ? 2 : 1;

    in = fopen(o.file, "rb");
    if (in == NULL) { fprintf(stderr, "sta-cli: cannot read %s: %s\n", o.file, strerror(errno)); return 1; }
    if (open_device(&dev) != 0) { fclose(in); return 1; }
    if (setup_radio(dev, &o, false, &rate) != 0) goto out;

    status = stasdr_sync_config(dev, nch == 2 ? STASDR_TX_X2 : STASDR_TX_X1, STASDR_FORMAT_SC16_Q11,
                                32, 16384, 16, 3500);
    if (status != 0) { fail("stream setup", status); goto out; }
    buf = calloc(block * 2, sizeof(int16_t));
    if (buf == NULL) { fprintf(stderr, "sta-cli: out of memory\n"); goto out; }

    for (ch = 0; ch < 2; ch++) {
        if ((o.channels & (1u << ch)) && (status = stasdr_enable_module(dev, STASDR_CHANNEL_TX(ch), true)) != 0) {
            fail("enable TX", status); goto out;
        }
    }
    if (o.repeat == 1) fprintf(stderr, "Transmitting %s ... (Ctrl-C stops)\n", o.file);
    else if (o.repeat == 0) fprintf(stderr, "Transmitting %s repeatedly ... (Ctrl-C stops)\n", o.file);
    else fprintf(stderr, "Transmitting %s %ld times ... (Ctrl-C stops)\n", o.file, o.repeat);

    while (!g_stop && (o.repeat == 0 || pass < o.repeat)) {
        size_t n = fread(buf, sizeof(int16_t) * 2, block, in);
        if (nch == 2) n &= ~(size_t)1;
        if (n == 0) {
            if (ferror(in)) { fprintf(stderr, "sta-cli: read failed\n"); goto stop; }
            pass++;
            rewind(in);
            continue;
        }
        status = stasdr_sync_tx(dev, buf, (unsigned)n, NULL, 5000);
        if (status != 0) { fail("transmit", status); goto stop; }
        sent += n / nch;
    }
    /* end with silence so the DAC does not hold the last sample */
    memset(buf, 0, block * 2 * sizeof(int16_t));
    stasdr_sync_tx(dev, buf, block, NULL, 5000);
    fprintf(stderr, "Sent %" PRIu64 " samples per channel (%.2f s).\n", sent, rate ? (double)sent / rate : 0.0);
    ret = 0;
stop:
    for (ch = 0; ch < 2; ch++) {
        if (o.channels & (1u << ch)) stasdr_enable_module(dev, STASDR_CHANNEL_TX(ch), false);
    }
out:
    fclose(in);
    free(buf);
    stasdr_close(dev);
    return ret;
}

static int cmd_clock(int argc, char **argv)
{
    struct stasdr *dev = NULL;
    int i, status = 0;

    if (open_device(&dev) != 0) return 1;
    for (i = 1; i < argc && status == 0; i++) {
        const char *v = (i + 1 < argc) ? argv[i + 1] : "";
        if (!strcmp(argv[i], "--ref")) {
            uint64_t hz;
            i++;
            if (!strcmp(v, "off")) {
                status = stasdr_set_pll_enable(dev, false);
            } else if (parse_u64(v, &hz)) {
                if ((status = stasdr_set_pll_refclk(dev, hz)) == 0) {
                    status = stasdr_set_pll_enable(dev, true);
                }
            } else {
                fprintf(stderr, "sta-cli: --ref takes a frequency (e.g. 10M) or off\n");
                status = -1;
            }
        } else if (!strcmp(argv[i], "--select")) {
            i++;
            if (!strcmp(v, "onboard")) status = stasdr_set_clock_select(dev, STASDR_CLOCK_SELECT_ONBOARD);
            else if (!strcmp(v, "external")) status = stasdr_set_clock_select(dev, STASDR_CLOCK_SELECT_EXTERNAL);
            else { fprintf(stderr, "sta-cli: --select takes onboard or external\n"); status = -1; }
        } else if (!strcmp(argv[i], "--out")) {
            i++;
            if (!strcmp(v, "on") || !strcmp(v, "off")) status = stasdr_set_clock_output(dev, !strcmp(v, "on"));
            else { fprintf(stderr, "sta-cli: --out takes on or off\n"); status = -1; }
        } else {
            fprintf(stderr, "sta-cli: unknown option %s (see 'sta-cli help clock')\n", argv[i]);
            status = -1;
        }
    }
    if (status != 0) {
        stasdr_close(dev);
        return status < -1 || status > 0 ? fail("clock", status) : 2;
    }

    /* report the state */
    {
        stasdr_clock_select sel;
        uint64_t ref = 0;
        bool pll = false, locked = false, out = false;
        if (stasdr_get_clock_select(dev, &sel) == 0)
            printf("Clock source   %s\n", sel == STASDR_CLOCK_SELECT_EXTERNAL ? "CLK IN (external 38.4 MHz)" : "on-board VCTCXO");
        if (stasdr_get_pll_enable(dev, &pll) == 0 && pll) {
            stasdr_get_pll_refclk(dev, &ref);
            for (i = 0; i < 20; i++) {   /* up to ~2 s for lock */
                if (stasdr_get_pll_lock_state(dev, &locked) != 0 || locked) break;
                sleep_ms(100);
            }
            printf("REF IN         %.3f MHz, %s\n", ref / 1e6, locked ? "locked" : "NOT locked (check the reference on REF IN)");
        } else {
            printf("REF IN         not used (free-running, factory trim)\n");
        }
        if (stasdr_get_clock_output(dev, &out) == 0)
            printf("CLK OUT        %s\n", out ? "on" : "off");
    }
    stasdr_close(dev);
    return 0;
}

/* ------------------------------------------------------------------ dispatch */

struct command {
    const char *name;
    int (*fn)(int, char **);
    const char *summary;
    const char *args;
    const char *help;
};

static int cmd_flash_firmware(int c, char **v) { return cmd_image(c, v, "flash-firmware"); }
static int cmd_load_fpga(int c, char **v)      { return cmd_image(c, v, "load-fpga"); }
static int cmd_flash_fpga(int c, char **v)     { return cmd_image(c, v, "flash-fpga"); }
static int cmd_help(int c, char **v);

#define LIVE_SOURCE "[-i FILE -r RATE [--format sc16|cf32]]"

static const struct command commands[] = {
    { "probe", cmd_probe, "List connected modules", "",
      "List connected STA-SDR modules, including any waiting in the FX3 bootloader." },
    { "info", cmd_info, "Board, versions and temperature", "",
      "Board, serial number, USB speed, firmware and FPGA versions, transceiver temperature." },
    { "fft", cmd_fft, "Live spectrum (FFT) in the terminal",
      "-f FREQ [-r RATE] [-g GAIN | --agc] [-c 1|2] [--size N] [--avg N] [--hold]\n"
      "        [--scale MIN:MAX] [--fps N] [--frames N] [--ascii] " LIVE_SOURCE,
      "Live spectrum analyser in the terminal. -r defaults to 10M (10 MHz wide). Without -g\n"
      "  the automatic gain control (AGC) sets the gain.\n"
      "  --size N         FFT points, a power of two from 64 to 65536 (default 1024)\n"
      "  --avg N          average over N updates (default 1: none)\n"
      "  --hold           also show the maximum each bin has reached\n"
      "  --scale MIN:MAX  fixed scale in dBFS, e.g. --scale -110:-20 (default: automatic)\n"
      "  --fps N          updates per second (default 15)\n"
      "  --frames N       stop after N updates; with output to a file, prints N plain-text spectra\n"
      "  --ascii          plain ASCII characters, for terminals without Unicode\n"
      "  -i FILE          show a recording (for example from 'sta-cli rx') instead of the module;\n"
      "                   -r is the rate it was recorded at. On screen it plays in a loop.\n"
      "  Keys: left/right tune by a tenth of the span, up/down change the gain by 3 dB, a turns\n"
      "  the AGC on or off, h max hold, r rescale, space pause, q quit." },
    { "waterfall", cmd_waterfall, "Live waterfall (spectrum over time)",
      "-f FREQ [-r RATE] [-g GAIN | --agc] [-c 1|2] [--size N] [--scale MIN:MAX]\n"
      "        [--fps N] [--frames N] [--ascii] " LIVE_SOURCE,
      "Scrolling waterfall: one line per update, newest at the top, brighter is stronger.\n"
      "  Options and keys as for fft; --fps sets the lines per second (default 10)." },
    { "level", cmd_level, "Live signal level and clipping",
      "-f FREQ [-r RATE] [-g GAIN | --agc] [-c 1|2] [--fps N] [--frames N] [--ascii] " LIVE_SOURCE,
      "Live RMS and peak level in dBFS, with a warning when the converter clips. Use it to\n"
      "  set the gain: keep the peak below about -6 dBFS. Keys: up/down gain, a AGC, q quit." },
    { "rx", cmd_rx, "Record I/Q samples to a file",
      "-f FREQ -r RATE -o FILE [-n COUNT] [-b BW] [-g GAIN | --agc] [-c 1|2|1,2] [--format sc16|cf32]",
      "Receive I/Q samples to a file ('-' for stdout). Values take k, M and G suffixes.\n"
      "  -n is samples per channel; without it, receives until Ctrl-C. Bandwidth defaults to 80% of\n"
      "  the rate. sc16: interleaved little-endian int16 I,Q, full scale +/-2048. With -c 1,2 the\n"
      "  channels are interleaved sample by sample (RX1, RX2, RX1, ...)." },
    { "tx", cmd_tx, "Transmit I/Q samples from a file",
      "-f FREQ -r RATE -i FILE [-b BW] [-g GAIN] [-c 1|2|1,2] [--repeat N]",
      "Transmit an sc16 file. --repeat 0 repeats until Ctrl-C. Terminate or attach an antenna\n"
      "  to the TX port first, and start with a low gain." },
    { "tone", cmd_tone, "Transmit a test tone",
      "-f FREQ [-r RATE] [-g GAIN] [--offset HZ] [--amplitude A] [-c 1|2|1,2] [--seconds S]",
      "Transmit a continuous tone at FREQ + offset. The offset (default 100k) keeps the tone\n"
      "  clear of the carrier leakage at FREQ. -r defaults to 1M. -g is the TX gain, default 10 dB:\n"
      "  roughly -50 dBm (60 dB is roughly 0 dBm). --amplitude 0 to 1 (default 0.5). Without\n"
      "  --seconds, transmits until q or Ctrl-C. Attach an antenna or an attenuator to the TX port\n"
      "  first, and use a frequency you are allowed to transmit on." },
    { "clock", cmd_clock, "Show or set the reference clock",
      "[--ref 10M|off] [--select onboard|external] [--out on|off]",
      "Show or set the reference: lock to REF IN, use CLK IN, or drive CLK OUT." },
    { "flash-firmware", cmd_flash_firmware, "Update the FX3 firmware", "FILE",
      "Write FX3 firmware to the module's flash." },
    { "load-fpga", cmd_load_fpga, "Load an FPGA image until power-off", "FILE",
      "Load an FPGA image now. It is lost at the next power-off." },
    { "flash-fpga", cmd_flash_fpga, "Store the FPGA image loaded at power-up", "FILE | --erase",
      "Store the FPGA image the module loads at power-up, or erase it." },
    { "recover", cmd_recover, "Start a module stuck in the FX3 bootloader", "FILE",
      "Load firmware into a module waiting in the FX3 bootloader (RAM only), then use flash-firmware." },
    { "menu", cmd_menu, "Interactive menu", "",
      "Menu for the common tasks: find the module, live views, recording and a test tone. Each\n"
      "  entry shows the command it runs. 'sta-cli' with no command opens it in a terminal." },
    { "update", cmd_update, "Install the latest STA SDK release", "[--check] [--yes] [--download DIR]",
      "Ask GitHub for the latest STA SDK release and, if it is newer, download the package for this\n"
      "  computer, check its SHA-256 against the release's SHA256SUMS and install it: installer on\n"
      "  macOS, apt on Debian and Ubuntu (both ask for your password through sudo), and on Windows\n"
      "  a copy over the SDK folder once sta-cli exits. --check only reports. --yes doesn't ask first.\n"
      "  --download DIR saves and checks the package without installing it. Needs curl or wget.\n"
      "  The menu checks for a new release once a day; STA_NO_UPDATE_CHECK=1 turns that off." },
    { "version", cmd_version, "Print the versions", "",
      "Print the sta-cli and library versions." },
    { "help", cmd_help, "Help for a command", "[COMMAND]",
      "Show help for all commands or one command." },
};
#define NUM_COMMANDS (sizeof(commands) / sizeof(commands[0]))

static void usage(FILE *f)
{
    size_t i;
    fprintf(f, "sta-cli %s: command-line tool for the STA-SDR\n\n"
               "usage: sta-cli [-d DEVICE] [-v LEVEL] COMMAND [options]\n"
               "       sta-cli                  (in a terminal: interactive menu)\n\n"
               "  -d DEVICE   module to use, e.g. -d \"*:serial=57a00004\" (default: the first one found)\n"
               "  -v LEVEL    log level: error, warning (default), info, debug, verbose\n\n"
               "commands:\n", STA_SDK_VERSION);
    for (i = 0; i < NUM_COMMANDS; i++) {
        fprintf(f, "  %-15s %s\n", commands[i].name, commands[i].summary);
    }
    fprintf(f, "\n'sta-cli help COMMAND' lists a command's options. Values take k, M and G: -f 2.437G -r 20M\n"
               "(a plain -f 2437 is read as MHz, a plain -r 20 as MSPS).\n");
}

static int cmd_help(int argc, char **argv)
{
    size_t i;
    if (argc < 2) {
        usage(stdout);
        return 0;
    }
    for (i = 0; i < NUM_COMMANDS; i++) {
        if (!strcmp(argv[1], commands[i].name)) {
            printf("sta-cli %s%s%s\n\n  %s\n", commands[i].name, commands[i].args[0] ? " " : "",
                   commands[i].args, commands[i].help);
            return 0;
        }
    }
    fprintf(stderr, "sta-cli: no command '%s'\n", argv[1]);
    return 2;
}

int run_command(int argc, char **argv)
{
    size_t c;
    for (c = 0; c < NUM_COMMANDS; c++) {
        if (!strcmp(argv[0], commands[c].name)) {
            return commands[c].fn(argc, argv);
        }
    }
    fprintf(stderr, "sta-cli: no command '%s'\n\n", argv[0]);
    usage(stderr);
    return 2;
}

int main(int argc, char **argv)
{
    int i = 1;

#ifdef _WIN32
    {
        /* UTF-8 console output for the whole run (restored at exit) */
        struct term t;
        term_init(&t, false);
    }
#endif
    stasdr_log_set_verbosity(STASDR_LOG_LEVEL_WARNING);
    while (i < argc && argv[i][0] == '-') {
        if (!strcmp(argv[i], "-d") && i + 1 < argc) {
            g_device = argv[i + 1];
            i += 2;
        } else if (!strcmp(argv[i], "-v") && i + 1 < argc) {
            const char *l = argv[i + 1];
            stasdr_log_level lvl = !strcmp(l, "verbose") ? STASDR_LOG_LEVEL_VERBOSE :
                                   !strcmp(l, "debug")   ? STASDR_LOG_LEVEL_DEBUG :
                                   !strcmp(l, "info")    ? STASDR_LOG_LEVEL_INFO :
                                   !strcmp(l, "error")   ? STASDR_LOG_LEVEL_ERROR : STASDR_LOG_LEVEL_WARNING;
            stasdr_log_set_verbosity(lvl);
            i += 2;
        } else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            usage(stdout);
            return 0;
        } else if (!strcmp(argv[i], "--version")) {
            return cmd_version(0, NULL);
        } else {
            fprintf(stderr, "sta-cli: unknown option %s\n\n", argv[i]);
            usage(stderr);
            return 2;
        }
    }
    if (i >= argc) {
        if (term_interactive()) {
            return cmd_menu(0, NULL);
        }
        usage(stderr);
        return 2;
    }
    if (!strcmp(argv[i], "menu")) {
        return cmd_menu(argc - i, argv + i);
    }
    catch_ctrl_c(true);
    return run_command(argc - i, argv + i);
}
