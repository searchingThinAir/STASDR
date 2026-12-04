/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2017 Nuand LLC
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */
/* Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE. */
#include <string.h>

#include <libstasdr.h>

#include "helpers/interleave.h"

size_t _interleave_calc_num_channels(stasdr_channel_layout layout)
{
    switch (layout) {
        case STASDR_RX_X1:
        case STASDR_TX_X1:
            return 1;
        case STASDR_RX_X2:
        case STASDR_TX_X2:
            return 2;
    }

    return 0;
}

size_t _interleave_calc_bytes_per_sample(stasdr_format format)
{
    switch (format) {
        case STASDR_FORMAT_SC8_Q7:
        case STASDR_FORMAT_SC8_Q7_META:
            return 2;

        case STASDR_FORMAT_SC16_Q11_PACKED:
        case STASDR_FORMAT_SC16_Q11:
        case STASDR_FORMAT_SC16_Q11_META:
        case STASDR_FORMAT_PACKET_META:
            return 4;
    }

    return 0;
}

size_t _interleave_calc_metadata_bytes(stasdr_format format)
{
    switch (format) {
        case STASDR_FORMAT_SC8_Q7_META:
        case STASDR_FORMAT_SC16_Q11_META:
        case STASDR_FORMAT_PACKET_META:
            return 0x10;
        case STASDR_FORMAT_SC8_Q7:
        case STASDR_FORMAT_SC16_Q11_PACKED:
        case STASDR_FORMAT_SC16_Q11:
            return 0;
    }

    return 0;
}

int _interleave_interleave_buf(stasdr_channel_layout layout,
                               stasdr_format format,
                               unsigned int buffer_size,
                               void *samples)
{
    void *buf;
    uint8_t *srcptr, *dstptr;
    size_t num_channels = _interleave_calc_num_channels(layout);
    size_t samp_size, meta_size, samps_per_ch;
    size_t srcidx, dstidx, samp, ch;

    // Easy:
    if (num_channels < 2) {
        return 0;
    }

    // Placeholder for an actually efficient algorithm
    samp_size    = _interleave_calc_bytes_per_sample(format);
    meta_size    = _interleave_calc_metadata_bytes(format);
    samps_per_ch = buffer_size / num_channels;
    buf          = malloc(samp_size * buffer_size);
    srcptr       = samples;
    dstptr       = buf;

    if (NULL == buf) {
        return STASDR_ERR_MEM;
    }

    // Copy metadata if applicable
    if (meta_size > 0) {
        memcpy(dstptr, srcptr, meta_size);
        srcptr += meta_size;
        dstptr += meta_size;
        samps_per_ch -= (meta_size / samp_size / num_channels);
    }

    // Iterate...
    for (ch = 0; ch < num_channels; ++ch) {
        srcidx = samps_per_ch * ch;
        for (samp = 0; samp < samps_per_ch; ++samp) {
            dstidx = (samp * num_channels) + ch;
            memcpy(dstptr + (dstidx * samp_size),
                   srcptr + ((srcidx + samp) * samp_size),
                   samp_size);
        }
    }

    // Copy back...
    memcpy(samples, buf, buffer_size * samp_size);

    // Done
    free(buf);

    return 0;
}

int _interleave_deinterleave_buf(stasdr_channel_layout layout,
                                 stasdr_format format,
                                 unsigned int buffer_size,
                                 void *samples)
{
    void *buf;
    uint8_t *srcptr, *dstptr;
    size_t num_channels = _interleave_calc_num_channels(layout);
    size_t samp_size, meta_size, samps_per_ch;
    size_t srcidx, dstidx, samp, ch;

    // Easy:
    if (num_channels < 2) {
        return 0;
    }

    // Placeholder for an actually efficient algorithm
    samp_size    = _interleave_calc_bytes_per_sample(format);
    meta_size    = _interleave_calc_metadata_bytes(format);
    samps_per_ch = buffer_size / num_channels;
    buf          = malloc(samp_size * buffer_size);
    srcptr       = samples;
    dstptr       = buf;

    if (NULL == buf) {
        return STASDR_ERR_MEM;
    }

    // Copy metadata if applicable
    if (meta_size > 0) {
        memcpy(dstptr, srcptr, meta_size);
        srcptr += meta_size;
        dstptr += meta_size;
        samps_per_ch -= (meta_size / samp_size / num_channels);
    }

    // Iterate...
    for (samp = 0; samp < samps_per_ch; ++samp) {
        srcidx = num_channels * samp;
        for (ch = 0; ch < num_channels; ++ch) {
            dstidx = (samps_per_ch * ch) + samp;
            memcpy(dstptr + (dstidx * samp_size),
                   srcptr + ((srcidx + ch) * samp_size), samp_size);
        }
    }

    // Copy back...
    memcpy(samples, buf, buffer_size * samp_size);

    // Done
    free(buf);

    return 0;
}
