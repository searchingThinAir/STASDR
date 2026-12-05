/*
 * sta-cli: FFT and power spectrum (iterative radix-2, written for sta-cli).
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#include "dsp.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TWO_PI 6.283185307179586

int fft_init(struct fft *f, unsigned n)
{
    unsigned i, bits = 0;
    double sum = 0;

    memset(f, 0, sizeof(*f));
    if (n < 16 || (n & (n - 1)) != 0) {
        return -1;
    }
    while ((1u << bits) < n) bits++;
    f->n = n;
    f->re = malloc(n * sizeof(float));
    f->im = malloc(n * sizeof(float));
    f->win = malloc(n * sizeof(float));
    f->cs = malloc(n / 2 * sizeof(float));
    f->sn = malloc(n / 2 * sizeof(float));
    f->rev = malloc(n * sizeof(unsigned));
    if (!f->re || !f->im || !f->win || !f->cs || !f->sn || !f->rev) {
        fft_free(f);
        return -1;
    }
    for (i = 0; i < n; i++) {
        unsigned r = 0, b;
        double x = TWO_PI * i / n;
        /* 4-term Blackman-Harris: about -92 dB sidelobes, enough for a 12-bit converter */
        f->win[i] = (float)(0.35875 - 0.48829 * cos(x) + 0.14128 * cos(2 * x) - 0.01168 * cos(3 * x));
        sum += f->win[i];
        for (b = 0; b < bits; b++) {
            r |= ((i >> b) & 1u) << (bits - 1 - b);
        }
        f->rev[i] = r;
    }
    for (i = 0; i < n / 2; i++) {
        f->cs[i] = (float)cos(TWO_PI * i / n);
        f->sn[i] = (float)sin(TWO_PI * i / n);
    }
    /* Samples are Q11 (full scale 2048); the window's sum is its coherent gain. */
    f->scale = 1.0 / ((2048.0 * sum) * (2048.0 * sum));
    return 0;
}

void fft_free(struct fft *f)
{
    free(f->re);
    free(f->im);
    free(f->win);
    free(f->cs);
    free(f->sn);
    free(f->rev);
    memset(f, 0, sizeof(*f));
}

void fft_power(struct fft *f, const int16_t *iq, double *acc)
{
    const unsigned n = f->n;
    float *re = f->re, *im = f->im;
    unsigned i, len;

    for (i = 0; i < n; i++) {
        unsigned j = f->rev[i];
        re[j] = iq[2 * i] * f->win[i];
        im[j] = iq[2 * i + 1] * f->win[i];
    }
    for (len = 2; len <= n; len <<= 1) {
        unsigned half = len / 2, step = n / len, k, s;
        for (s = 0; s < n; s += len) {
            for (k = 0; k < half; k++) {
                unsigned a = s + k, b = a + half;
                float wr = f->cs[k * step], wi = -f->sn[k * step];
                float tr = re[b] * wr - im[b] * wi;
                float ti = re[b] * wi + im[b] * wr;
                re[b] = re[a] - tr;
                im[b] = im[a] - ti;
                re[a] += tr;
                im[a] += ti;
            }
        }
    }
    for (i = 0; i < n; i++) {
        acc[(i + n / 2) & (n - 1)] += ((double)re[i] * re[i] + (double)im[i] * im[i]) * f->scale;
    }
}

double to_db(double p)
{
    return p > 1e-20 ? 10.0 * log10(p) : -200.0;
}
