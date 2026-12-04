/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2015 Nuand LLC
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
#include <inttypes.h>

#include "log.h"
#include "helpers/version.h"

#include "capabilities.h"

uint64_t stasdr1_get_fw_capabilities(const struct stasdr_version *fw_version)
{
    uint64_t capabilities = 0;

    if (version_fields_greater_or_equal(fw_version, 1, 7, 1)) {
        capabilities |= STASDR_CAP_FW_LOOPBACK;
    }

    if (version_fields_greater_or_equal(fw_version, 1, 8, 0)) {
        capabilities |= STASDR_CAP_QUERY_DEVICE_READY;
    }

    if (version_fields_greater_or_equal(fw_version, 1, 9, 0)) {
        capabilities |= STASDR_CAP_READ_FW_LOG_ENTRY;
    }

    if (version_fields_greater_or_equal(fw_version, 2, 3, 0)) {
        capabilities |= STASDR_CAP_FW_FLASH_ID;
    }

    if (version_fields_greater_or_equal(fw_version, 2, 3, 1)) {
        capabilities |= STASDR_CAP_FW_FPGA_SOURCE;
    }

    if (version_fields_greater_or_equal(fw_version, 2, 4, 0)) {
        capabilities |= STASDR_CAP_FW_SHORT_PACKET;
    }

    return capabilities;
}

uint64_t stasdr1_get_fpga_capabilities(const struct stasdr_version *fpga_version)
{
    uint64_t capabilities = 0;

    if (version_fields_greater_or_equal(fpga_version, 0, 0, 4)) {
        capabilities |= STASDR_CAP_UPDATED_DAC_ADDR;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 0, 5)) {
        capabilities |= STASDR_CAP_XB200;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 1, 0)) {
        capabilities |= STASDR_CAP_TIMESTAMPS;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 2, 0)) {
        capabilities |= STASDR_CAP_FPGA_TUNING;
        capabilities |= STASDR_CAP_SCHEDULED_RETUNE;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 3, 0)) {
        capabilities |= STASDR_CAP_PKT_HANDLER_FMT;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 3, 2)) {
        capabilities |= STASDR_CAP_VCTCXO_TRIMDAC_READ;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 4, 0)) {
        capabilities |= STASDR_CAP_ATOMIC_NINT_NFRAC_WRITE;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 4, 1)) {
        capabilities |= STASDR_CAP_MASKED_XBIO_WRITE;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 5, 0)) {
        capabilities |= STASDR_CAP_VCTCXO_TAMING_MODE;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 6, 0)) {
        capabilities |= STASDR_CAP_TRX_SYNC_TRIG;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 7, 0)) {
        capabilities |= STASDR_CAP_AGC_DC_LUT;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 12, 0)) {
        capabilities |= STASDR_CAP_FPGA_PACKET_META;
    }

    if (version_fields_greater_or_equal(fpga_version, 0, 15, 0)) {
        capabilities |= STASDR_CAP_FPGA_8BIT_SAMPLES;
    }

    return capabilities;
}
