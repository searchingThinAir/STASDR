/*
 * sta-cli: FFT and power spectrum.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Searching Thin Air Ltd.
 */
#ifndef STA_CLI_DSP_H
#define STA_CLI_DSP_H

#include <stdint.h>

struct fft {
    unsigned n;            /* points, a power of two */
    float *re, *im;        /* work buffers */
    float *win;            /* Blackman-Harris window */
    float *cs, *sn;        /* twiddle factors */
    unsigned *rev;         /* bit-reversed index */
    double scale;          /* power scale: a full-scale complex tone reads 1.0 (0 dBFS) */
};

int fft_init(struct fft *f, unsigned n);
void fft_free(struct fft *f);
/* Window n SC16 Q11 samples (I, Q interleaved), transform them and add the power of
 * each bin to acc[0..n-1], reordered so that acc[n/2] is DC and acc[0] is -rate/2. */
void fft_power(struct fft *f, const int16_t *iq, double *acc);
/* 10 log10(p), and -200 for zero. */
double to_db(double p);

#endif
