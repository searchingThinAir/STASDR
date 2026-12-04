/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2014 Nuand LLC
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
#include "xb100.h"

#include "log.h"

int xb100_attach(struct stasdr *dev)
{
    return 0;
}

void xb100_detach(struct stasdr *dev)
{
}

int xb100_enable(struct stasdr *dev, bool enable)
{
    int status = 0;

    const uint32_t mask =
        STASDR_XB100_LED_D1        |
        STASDR_XB100_LED_D2        |
        STASDR_XB100_LED_D3        |
        STASDR_XB100_LED_D4        |
        STASDR_XB100_LED_D5        |
        STASDR_XB100_LED_D6        |
        STASDR_XB100_LED_D7        |
        STASDR_XB100_LED_D8        |
        STASDR_XB100_TLED_RED      |
        STASDR_XB100_TLED_GREEN    |
        STASDR_XB100_TLED_BLUE;

    const uint32_t outputs = mask;
    const uint32_t default_values = mask;

    if (enable) {
        status = dev->backend->expansion_gpio_dir_write(dev, mask, outputs);
        if (status == 0) {
            status = dev->backend->expansion_gpio_write(dev, mask, default_values);
        }
    }

    return status;
}

int xb100_init(struct stasdr *dev)
{
    return 0;
}

int xb100_gpio_read(struct stasdr *dev, uint32_t *val)
{
    return dev->backend->expansion_gpio_read(dev, val);
}

int xb100_gpio_write(struct stasdr *dev, uint32_t val)
{
    return dev->backend->expansion_gpio_write(dev, 0xffffffff, val);
}

int xb100_gpio_masked_write(struct stasdr *dev, uint32_t mask, uint32_t val)
{
    return dev->backend->expansion_gpio_write(dev, mask, val);
}

int xb100_gpio_dir_read(struct stasdr *dev, uint32_t *val)
{
    return dev->backend->expansion_gpio_dir_read(dev, val);
}

int xb100_gpio_dir_write(struct stasdr *dev, uint32_t val)
{
    return xb100_gpio_dir_masked_write(dev, 0xffffffff, val);
}

int xb100_gpio_dir_masked_write(struct stasdr *dev, uint32_t mask, uint32_t val)
{
    return dev->backend->expansion_gpio_dir_write(dev, mask, val);
}
