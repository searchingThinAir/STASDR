/*
 * sta-cli update: install the latest STA SDK release from GitHub.
 *
 * Finds the newest release, downloads the package for this platform and its SHA256SUMS,
 * checks the SHA-256, then installs it the way the developer guide does: installer(8) on
 * macOS, apt on Debian/Ubuntu, and on Windows a copy over the SDK folder once sta-cli has
 * exited. Downloads use curl (or wget).
 *
 * The interactive menu also asks GitHub for the latest version, at most once a day, and says
 * when there is a newer one. It never installs anything by itself. STA_NO_UPDATE_CHECK=1 turns
 * that check off.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE /* mkdtemp(): macOS hides it when _POSIX_C_SOURCE is set */
#endif
#include "common.h"
#include "term.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#include <windows.h>
#define getpid _getpid
#define NULL_DEV "NUL"
#else
#include <sys/stat.h>
#include <unistd.h>
#define NULL_DEV "/dev/null"
#endif

#define STA_REPO "searchingThinAir/STASDR"
#define LATEST_API "https://api.github.com/repos/" STA_REPO "/releases/latest"
#define DOWNLOAD_BASE "https://github.com/" STA_REPO "/releases/download"
#define RELEASES_PAGE "https://github.com/" STA_REPO "/releases/latest"

/* ------------------------------------------------------------------ SHA-256 (FIPS 180-4) */

struct sha256 {
    uint32_t h[8];
    uint64_t len;          /* bytes hashed */
    unsigned char buf[64];
    size_t nbuf;
};

static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_block(struct sha256 *c, const unsigned char *p)
{
    uint32_t w[64], a, b, d, e, f, g, h, cc, t1, t2;
    int i;
    for (i = 0; i < 16; i++) {
        w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    }
    for (i = 16; i < 64; i++) {
        uint32_t s0 = ROTR(w[i - 15], 7) ^ ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ROTR(w[i - 2], 17) ^ ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = c->h[0]; b = c->h[1]; cc = c->h[2]; d = c->h[3];
    e = c->h[4]; f = c->h[5]; g = c->h[6]; h = c->h[7];
    for (i = 0; i < 64; i++) {
        t1 = h + (ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25)) + ((e & f) ^ (~e & g)) + K256[i] + w[i];
        t2 = (ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22)) + ((a & b) ^ (a & cc) ^ (b & cc));
        h = g; g = f; f = e; e = d + t1;
        d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}

static void sha256_init(struct sha256 *c)
{
    static const uint32_t h0[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    memcpy(c->h, h0, sizeof(h0));
    c->len = 0;
    c->nbuf = 0;
}

static void sha256_update(struct sha256 *c, const unsigned char *p, size_t n)
{
    c->len += n;
    while (n > 0) {
        size_t k = 64 - c->nbuf < n ? 64 - c->nbuf : n;
        memcpy(c->buf + c->nbuf, p, k);
        c->nbuf += k;
        p += k;
        n -= k;
        if (c->nbuf == 64) {
            sha256_block(c, c->buf);
            c->nbuf = 0;
        }
    }
}

static void sha256_hex(struct sha256 *c, char out[65])
{
    static const unsigned char pad[64] = { 0x80 };
    unsigned char lenb[8];
    uint64_t bits = c->len * 8;
    int i;
    for (i = 0; i < 8; i++) lenb[i] = (unsigned char)(bits >> (56 - 8 * i));
    sha256_update(c, pad, (c->nbuf < 56 ? 56 : 120) - c->nbuf);
    sha256_update(c, lenb, 8);
    for (i = 0; i < 8; i++) sprintf(out + 8 * i, "%08x", (unsigned)c->h[i]);
    out[64] = '\0';
}

/* SHA-256 of a file as hex; false if it can't be read. */
static bool sha256_file(const char *path, char out[65])
{
    unsigned char b[65536];
    struct sha256 c;
    size_t n;
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    sha256_init(&c);
    while ((n = fread(b, 1, sizeof(b), f)) > 0) sha256_update(&c, b, n);
    if (ferror(f)) {
        fclose(f);
        return false;
    }
    fclose(f);
    sha256_hex(&c, out);
    return true;
}

/* ------------------------------------------------------------------ helpers */

/* "1.2.3" or "v1.2.3" -> comparable number; false if it isn't one. */
static bool version_value(const char *s, unsigned long *out)
{
    unsigned a, b, c;
    char tail;
    if (s[0] == 'v') s++;
    if (sscanf(s, "%u.%u.%u%c", &a, &b, &c, &tail) != 3 || a > 999 || b > 999 || c > 999) return false;
    *out = (unsigned long)a * 1000000UL + b * 1000UL + c;
    return true;
}

static bool have_command(const char *name)
{
    char cmd[128];
#ifdef _WIN32
    snprintf(cmd, sizeof(cmd), "where %s >NUL 2>&1", name);
#else
    snprintf(cmd, sizeof(cmd), "command -v %s >/dev/null 2>&1", name);
#endif
    return system(cmd) == 0;
}

/* Download url to path with curl, or wget. quick: give up after 3 seconds, say nothing. */
static bool fetch_ex(const char *url, const char *path, bool quick)
{
    char cmd[2048];
    if (have_command("curl")) {
        snprintf(cmd, sizeof(cmd), quick ? "curl -fsSL --max-time 3 -o \"%s\" \"%s\" 2>" NULL_DEV
                                         : "curl -fsSL --retry 3 --connect-timeout 15 -o \"%s\" \"%s\"", path, url);
    } else if (have_command("wget")) {
        snprintf(cmd, sizeof(cmd), quick ? "wget -q -T 3 -t 1 -O \"%s\" \"%s\"" : "wget -q -T 15 -O \"%s\" \"%s\"",
                 path, url);
    } else {
        if (!quick) fprintf(stderr, "sta-cli: update needs curl or wget.\n");
        return false;
    }
    return system(cmd) == 0;
}

static bool fetch(const char *url, const char *path)
{
    return fetch_ex(url, path, false);
}

static char *read_text(const char *path)
{
    long n;
    char *s;
    FILE *f = fopen(path, "rb");
    if (f == NULL) return NULL;
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || n > 4 * 1024 * 1024 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    s = malloc((size_t)n + 1);
    if (s != NULL) {
        size_t got = fread(s, 1, (size_t)n, f);
        s[got] = '\0';
    }
    fclose(f);
    return s;
}

/* The value of "tag_name" in GitHub's release JSON, without its leading 'v'. */
static bool latest_tag(const char *json, char *tag, size_t cap)
{
    const char *p = strstr(json, "\"tag_name\"");
    size_t n = 0;
    if (p == NULL || (p = strchr(p + 10, '"')) == NULL) return false;
    p++;
    if (*p == 'v') p++;
    while (p[n] && p[n] != '"' && n + 1 < cap) n++;
    if (p[n] != '"' || n == 0) return false;
    memcpy(tag, p, n);
    tag[n] = '\0';
    return true;
}

/* The SHA-256 that SHA256SUMS lists for name. */
static bool listed_sum(const char *sums, const char *name, char out[65])
{
    const char *line = sums;
    size_t nl = strlen(name);
    while (line && *line) {
        const char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) : strlen(line);
        if (len > 66 + nl - 1 && line[64] == ' ') {
            const char *fn = line + 65;
            if (*fn == ' ' || *fn == '*') fn++;
            if ((size_t)(line + len - fn) >= nl && !strncmp(fn, name, nl) &&
                (fn[nl] == '\n' || fn[nl] == '\r' || fn[nl] == '\0')) {
                memcpy(out, line, 64);
                out[64] = '\0';
                return true;
            }
        }
        line = end ? end + 1 : NULL;
    }
    return false;
}

static bool make_temp_dir(char *dir, size_t cap)
{
#ifdef _WIN32
    char base[MAX_PATH];
    DWORD n = GetTempPathA(sizeof(base), base);
    if (n == 0 || n >= sizeof(base)) return false;
    snprintf(dir, cap, "%ssta-update-%d", base, (int)getpid());
    return _mkdir(dir) == 0 || errno == EEXIST;
#else
    const char *t = getenv("TMPDIR");
    snprintf(dir, cap, "%s/sta-update-XXXXXX", t && *t ? t : "/tmp");
    return mkdtemp(dir) != NULL;
#endif
}

static void join(char *out, size_t cap, const char *dir, const char *name)
{
#ifdef _WIN32
    snprintf(out, cap, "%s\\%s", dir, name);
#else
    snprintf(out, cap, "%s/%s", dir, name);
#endif
}

static bool yes_no(const char *question)
{
    char line[16];
    printf("%s [y/N]: ", question);
    fflush(stdout);
    return fgets(line, sizeof(line), stdin) != NULL && (line[0] == 'y' || line[0] == 'Y');
}

#ifndef _WIN32
static const char *sudo(void)
{
    return geteuid() == 0 ? "" : "sudo ";
}
#endif

/* ------------------------------------------------------------------ per platform */

/* The release file for this platform, or NULL (with a reason) if there is none. */
static bool asset_name(const char *v, char *out, size_t cap)
{
#if defined(__APPLE__)
    snprintf(out, cap, "STA-SDK-%s.pkg", v);
    return true;
#elif defined(_WIN32) && (defined(_M_X64) || defined(__x86_64__))
    snprintf(out, cap, "STA-SDK-%s-windows-x64.zip", v);
    return true;
#elif defined(__linux__) && (defined(__x86_64__) || defined(__aarch64__))
#if defined(__x86_64__)
    const char *arch = "amd64";
#else
    const char *arch = "arm64";
#endif
    if (!have_command("dpkg") || !have_command("apt")) {
        fprintf(stderr, "sta-cli: the STA SDK packages are for Debian, Ubuntu and Raspberry Pi OS. On this\n"
                        "  system, build the new release from source: %s\n", RELEASES_PAGE);
        return false;
    }
    snprintf(out, cap, "sta-sdk_%s_%s.deb", v, arch);
    return true;
#else
    (void)v; (void)out; (void)cap;
    fprintf(stderr, "sta-cli: there is no STA SDK package for this platform. Build the new release from\n"
                    "  source: %s\n", RELEASES_PAGE);
    return false;
#endif
}

/* Was this sta-cli installed from the SDK package (so the package can replace it)? */
static bool installed_from_package(void)
{
#if defined(__APPLE__)
    return system("pkgutil --pkg-info com.searchingthinair.sta-sdk >/dev/null 2>&1") == 0;
#elif defined(_WIN32)
    return true; /* checked against the SDK folder in install() */
#elif defined(__linux__)
    return system("dpkg-query -W -f='${Status}' sta-sdk 2>/dev/null | grep -q 'install ok installed'") == 0;
#else
    return false;
#endif
}

#ifdef _WIN32
/* The SDK folder this sta-cli.exe runs from: <folder>\bin\sta-cli.exe. */
static bool sdk_folder(char *out, size_t cap)
{
    char exe[MAX_PATH], check[MAX_PATH + 32];
    char *slash;
    DWORD n = GetModuleFileNameA(NULL, exe, sizeof(exe));
    int i;
    if (n == 0 || n >= sizeof(exe)) return false;
    for (i = 0; i < 2; i++) {
        if ((slash = strrchr(exe, '\\')) == NULL) return false;
        *slash = '\0';
    }
    snprintf(check, sizeof(check), "%s\\share\\sta-sdk\\NOTICE", exe);
    if (GetFileAttributesA(check) == INVALID_FILE_ATTRIBUTES) return false;
    snprintf(out, cap, "%s", exe);
    return true;
}

/* PowerShell single-quoted string: double any single quote. */
static void ps_quote(FILE *f, const char *s)
{
    fputc('\'', f);
    for (; *s; s++) {
        if (*s == '\'') fputc('\'', f);
        fputc(*s, f);
    }
    fputc('\'', f);
}
#endif

/* Install the downloaded package. */
static int install(const char *dir, const char *file, const char *version)
{
    char cmd[2048];
#if defined(__APPLE__)
    printf("Installing STA SDK %s (sudo asks for your password) ...\n", version);
    fflush(stdout);
    snprintf(cmd, sizeof(cmd), "%sinstaller -pkg \"%s\" -target /", sudo(), file);
    (void)dir;
    if (system(cmd) != 0) {
        fprintf(stderr, "sta-cli: the installer failed. To install by hand: sudo installer -pkg \"%s\" -target /\n", file);
        return 1;
    }
#elif defined(_WIN32)
    char folder[MAX_PATH], unpack[MAX_PATH + 32], script[MAX_PATH + 32], from[MAX_PATH + 64];
    FILE *f;
    if (!sdk_folder(folder, sizeof(folder))) {
        fprintf(stderr, "sta-cli: this sta-cli.exe is not in an STA SDK folder (<folder>\\bin\\sta-cli.exe).\n"
                        "  Unzip %s yourself.\n", file);
        return 1;
    }
    join(unpack, sizeof(unpack), dir, "unpacked");
    _mkdir(unpack);
    snprintf(cmd, sizeof(cmd), "tar -xf \"%s\" -C \"%s\"", file, unpack);
    if (system(cmd) != 0) {
        fprintf(stderr, "sta-cli: could not unpack %s\n", file);
        return 1;
    }
    snprintf(from, sizeof(from), "%s\\STA-SDK-%s", unpack, version);
    if (GetFileAttributesA(from) == INVALID_FILE_ATTRIBUTES) {
        fprintf(stderr, "sta-cli: %s does not contain STA-SDK-%s\\\n", file, version);
        return 1;
    }
    /* sta-cli.exe and stasdr.dll are in use until this process exits: a helper copies the new
     * files over the SDK folder once it has. */
    join(script, sizeof(script), dir, "finish-update.ps1");
    if ((f = fopen(script, "w")) == NULL) {
        fprintf(stderr, "sta-cli: could not write %s\n", script);
        return 1;
    }
    fprintf(f, "$ErrorActionPreference = 'Stop'\n");
    fprintf(f, "Wait-Process -Id %d -Timeout 300 -ErrorAction SilentlyContinue\n", (int)getpid());
    fprintf(f, "Start-Sleep -Milliseconds 300\ntry {\n    Copy-Item -Path (Join-Path ");
    ps_quote(f, from);
    fprintf(f, " '*') -Destination ");
    ps_quote(f, folder);
    fprintf(f, " -Recurse -Force\n    Write-Host 'STA SDK updated to %s in ", version);
    fputs(folder, f);
    fprintf(f, ".'\n} catch {\n    Write-Host \"STA SDK update failed: $($_.Exception.Message)\"\n"
               "    Write-Host 'Close programs that use the SDK (GNU Radio, Python) and run sta-cli update again.'\n"
               "    exit 1\n}\nRemove-Item -Recurse -Force ");
    ps_quote(f, dir);
    fprintf(f, " -ErrorAction SilentlyContinue\n");
    fclose(f);
    snprintf(cmd, sizeof(cmd), "start \"\" /b powershell -NoProfile -ExecutionPolicy Bypass -File \"%s\"", script);
    if (system(cmd) != 0) {
        fprintf(stderr, "sta-cli: could not start the update helper (%s)\n", script);
        return 1;
    }
    printf("STA SDK %s is unpacked. It replaces the files in %s as soon as sta-cli exits.\n", version, folder);
    return 0;
#elif defined(__linux__)
    printf("Installing STA SDK %s (sudo may ask for your password) ...\n", version);
    fflush(stdout);
    snprintf(cmd, sizeof(cmd), "%sapt install -y \"%s\"", sudo(), file);
    (void)dir;
    if (system(cmd) != 0) {
        fprintf(stderr, "sta-cli: apt failed. To install by hand: sudo apt install \"%s\"\n", file);
        return 1;
    }
#else
    (void)dir; (void)file; (void)version; (void)cmd;
    return 1;
#endif
#ifndef _WIN32
    printf("STA SDK %s installed. Run 'sta-cli version' to check.\n", version);
    return 0;
#endif
}

/* ------------------------------------------------------------------ command */

int cmd_update(int argc, char **argv)
{
    bool check = false, yes = false, force = false;
    const char *keep = NULL;   /* --download DIR: download and check only */
    char dir[1024], path[1200], sums_path[1200] = "", url[1024], tag[64], asset[128] = "", want[65], got[65];
    unsigned long cur = 0, latest = 0;
    bool cur_ok;
    char *json, *sums;
    int i, ret = 1;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--check")) check = true;
        else if (!strcmp(argv[i], "--yes") || !strcmp(argv[i], "-y")) yes = true;
        else if (!strcmp(argv[i], "--force")) force = true;
        else if (!strcmp(argv[i], "--download") && i + 1 < argc) keep = argv[++i];
        else {
            fprintf(stderr, "sta-cli: unknown option %s (see 'sta-cli help update')\n", argv[i]);
            return 2;
        }
    }

    if (keep != NULL) {
        snprintf(dir, sizeof(dir), "%s", keep);
#ifdef _WIN32
        _mkdir(dir);
#else
        mkdir(dir, 0755);
#endif
    } else if (!make_temp_dir(dir, sizeof(dir))) {
        fprintf(stderr, "sta-cli: could not create a temporary folder\n");
        return 1;
    }
    join(path, sizeof(path), dir, "latest.json");
    printf("Checking %s ...\n", RELEASES_PAGE);
    fflush(stdout);
    if (!fetch(LATEST_API, path) || (json = read_text(path)) == NULL) {
        fprintf(stderr, "sta-cli: could not reach GitHub. Check the internet connection, or download the SDK\n"
                        "  from %s\n", RELEASES_PAGE);
        goto out;
    }
    remove(path);
    if (!latest_tag(json, tag, sizeof(tag)) || !version_value(tag, &latest)) {
        free(json);
        fprintf(stderr, "sta-cli: GitHub's answer did not name a release\n");
        goto out;
    }
    free(json);
    cur_ok = version_value(STA_SDK_VERSION, &cur);

    printf("This sta-cli: %s. Latest release: %s.\n", STA_SDK_VERSION, tag);
    fflush(stdout);
    if (cur_ok && latest == cur && !force) {
        printf("Up to date.\n");
        ret = 0;
        goto out;
    }
    if (cur_ok && latest < cur && !force) {
        printf("This sta-cli is newer than the latest release.\n");
        ret = 0;
        goto out;
    }
    if (check) {
        if (!cur_ok || latest > cur) printf("Update available: run 'sta-cli update' to install %s.\n", tag);
        ret = 0;
        goto out;
    }
    if (!asset_name(tag, asset, sizeof(asset))) goto out;
    if (keep == NULL && !installed_from_package()) {
        fprintf(stderr, "sta-cli: this sta-cli was not installed from the STA SDK package (built from source?).\n"
                        "  Get %s from %s\n", tag, RELEASES_PAGE);
        goto out;
    }
    if (keep == NULL && !yes) {
        char q[96];
        if (!term_interactive()) {
            fprintf(stderr, "sta-cli: add --yes to update without asking\n");
            goto out;
        }
        snprintf(q, sizeof(q), "Download and install STA SDK %s?", tag);
        if (!yes_no(q)) {
            printf("Not updated.\n");
            ret = 0;
            goto out;
        }
    }

    printf("Downloading %s ...\n", asset);
    fflush(stdout);
    join(sums_path, sizeof(sums_path), dir, "SHA256SUMS");
    snprintf(url, sizeof(url), "%s/v%s/SHA256SUMS", DOWNLOAD_BASE, tag);
    if (!fetch(url, sums_path) || (sums = read_text(sums_path)) == NULL) {
        fprintf(stderr, "sta-cli: could not download %s\n", url);
        goto out;
    }
    if (!listed_sum(sums, asset, want)) {
        free(sums);
        fprintf(stderr, "sta-cli: release %s lists no %s\n", tag, asset);
        goto out;
    }
    free(sums);
    join(path, sizeof(path), dir, asset);
    snprintf(url, sizeof(url), "%s/v%s/%s", DOWNLOAD_BASE, tag, asset);
    if (!fetch(url, path)) {
        fprintf(stderr, "sta-cli: could not download %s\n", url);
        goto out;
    }
    if (!sha256_file(path, got) || strcmp(got, want) != 0) {
        fprintf(stderr, "sta-cli: %s does not match its SHA-256 in SHA256SUMS: not installed\n", asset);
        remove(path);
        goto out;
    }
    printf("SHA-256 checked: %s\n", got);
    if (keep != NULL) {
        printf("Downloaded to %s\n", path);
        ret = 0;
        goto out;
    }
    ret = install(dir, path, tag);
#ifdef _WIN32
    if (ret == 0) return 0; /* the helper uses the folder, then removes it */
#endif

out:
    if (keep == NULL) {
        if (asset[0]) {
            join(path, sizeof(path), dir, asset);
            remove(path);
        }
        if (sums_path[0]) remove(sums_path);
#ifdef _WIN32
        _rmdir(dir);
#else
        rmdir(dir);
#endif
    }
    return ret;
}

/* ------------------------------------------------------------------ the menu's daily check */

static bool cache_file(char *out, size_t cap)
{
#ifdef _WIN32
    const char *base = getenv("LOCALAPPDATA");
    if (base == NULL || !*base) return false;
    snprintf(out, cap, "%s\\sta-sdk", base);
    _mkdir(out);
    snprintf(out, cap, "%s\\sta-sdk\\update-check", base);
#else
    const char *xdg = getenv("XDG_CACHE_HOME"), *home = getenv("HOME");
    char d[1024];
    if (xdg != NULL && *xdg) snprintf(d, sizeof(d), "%s", xdg);
    else if (home != NULL && *home) snprintf(d, sizeof(d), "%s/.cache", home);
    else return false;
    mkdir(d, 0755);
    snprintf(out, cap, "%s/sta-sdk", d);
    mkdir(out, 0755);
    snprintf(out, cap, "%s/sta-sdk/update-check", d);
#endif
    return true;
}

bool update_available(char *version, size_t cap)
{
    char cache[1200], tmp[1300], tag[64] = "";
    const char *off = getenv("STA_NO_UPDATE_CHECK");
    unsigned long cur, latest;
    long long when = 0;
    time_t now = time(NULL);
    FILE *f;
    char *json;

    if ((off != NULL && *off && strcmp(off, "0") != 0) || !version_value(STA_SDK_VERSION, &cur)) return false;
    if (!cache_file(cache, sizeof(cache))) return false;
    if ((f = fopen(cache, "r")) != NULL) {
        if (fscanf(f, "%lld %63s", &when, tag) != 2) tag[0] = '\0';
        fclose(f);
    }
    if (tag[0] == '\0' || when > (long long)now || (long long)now - when > 24 * 3600) {
        snprintf(tmp, sizeof(tmp), "%s.json", cache);
        tag[0] = '\0';
        if (fetch_ex(LATEST_API, tmp, true) && (json = read_text(tmp)) != NULL) {
            if (!latest_tag(json, tag, sizeof(tag))) tag[0] = '\0';
            free(json);
        }
        remove(tmp);
        if ((f = fopen(cache, "w")) != NULL) {   /* also after a failure: try again tomorrow, not every time */
            fprintf(f, "%lld %s\n", (long long)now, tag[0] ? tag : "-");
            fclose(f);
        }
    }
    if (!version_value(tag, &latest) || latest <= cur) return false;
    snprintf(version, cap, "%s", tag);
    return true;
}
