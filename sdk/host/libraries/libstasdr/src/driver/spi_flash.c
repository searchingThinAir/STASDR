/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2013 Daniel Gröber <dxld AT darkboxed DOT org>
 * Copyright (C) 2013 Nuand LLC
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
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include <libstasdr.h>

#include "rel_assert.h"
#include "log.h"

#include "spi_flash.h"
#include "board/board.h"

static inline int check_eb_access(struct stasdr *dev,
                                  uint32_t erase_block, uint32_t count)
{
    if (erase_block >= dev->flash_arch->num_ebs) {
        log_debug("Invalid erase block: %u\n", erase_block);
        return STASDR_ERR_INVAL;
    } else if (count > dev->flash_arch->num_ebs) {
        log_debug("Invalid number of erase blocks: %u\n", count);
        return STASDR_ERR_INVAL;
    } else if ((erase_block + count) > dev->flash_arch->num_ebs) {
        log_debug("Requested operation extends past end of flash: "
                  "eb=%u, count=%u\n", erase_block, count);
        return STASDR_ERR_INVAL;
    } else {
        return 0;
    }
}

static inline int check_page_access(struct stasdr *dev,
                                    uint32_t page, uint32_t count)
{
    if (page >= dev->flash_arch->num_pages) {
        log_debug("Invalid page: %u\n", page);
        return STASDR_ERR_INVAL;
    } else if (count > dev->flash_arch->num_pages) {
        log_debug("Invalid number of pages: %u\n", count);
        return STASDR_ERR_INVAL;
    } else if ((page + count) > dev->flash_arch->num_pages) {
        log_debug("Requested operation extends past end of flash: "
                  "page=%u, count=%u\n", page, count);
        return STASDR_ERR_INVAL;
    } else {
        return 0;
    }
}

int spi_flash_erase(struct stasdr *dev, uint32_t erase_block, uint32_t count)
{
    int status = check_eb_access(dev, erase_block, count);

    if (status == 0) {
        status = dev->backend->erase_flash_blocks(dev, erase_block, count);
    }

    return status;
}

int spi_flash_read(struct stasdr *dev, uint8_t *buf,
                   uint32_t page, uint32_t count)
{
    int status = check_page_access(dev, page, count);

    if (status == 0) {
        status = dev->backend->read_flash_pages(dev, buf, page, count);
    }

    return status;;
}

int spi_flash_write(struct stasdr *dev, const uint8_t *buf,
                    uint32_t page, uint32_t count)
{
    int status = check_page_access(dev, page, count);

    if (status == 0) {
        status = dev->backend->write_flash_pages(dev, buf, page, count);
    }

    return status;
}

int spi_flash_verify(struct stasdr *dev, uint8_t *readback_buf,
                     const uint8_t *expected_buf, uint32_t page,
                     uint32_t count)
{
    int status = 0;
    size_t i;
    const size_t len = count * dev->flash_arch->psize_bytes;

    log_info("Verifying %u pages, starting at page %u\n", count, page);
    status = spi_flash_read(dev, readback_buf, page, count);

    if (status < 0) {
        log_debug("Failed to read from flash: %s\n", stasdr_strerror(status));
        return status;
    }

    for (i = 0; i < len; i++) {
        if (expected_buf[i] != readback_buf[i]) {
            status = STASDR_ERR_UNEXPECTED;
            log_info("Flash verification failed at byte %llu. "
                     "Read %02x, expected %02x\n",
                     i, readback_buf[i], expected_buf[i]);
            break;
        }
    }

    return status;
}

