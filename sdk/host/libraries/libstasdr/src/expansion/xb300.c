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
#include "xb300.h"

#include "log.h"

#define STASDR_XB_AUX_EN   0x000002
#define STASDR_XB_TX_LED   0x000010
#define STASDR_XB_RX_LED   0x000020
#define STASDR_XB_TRX_TXn  0x000040
#define STASDR_XB_TRX_RXn  0x000080
#define STASDR_XB_TRX_MASK 0x0000c0
#define STASDR_XB_PA_EN    0x000200
#define STASDR_XB_LNA_ENn  0x000400
#define STASDR_XB_CS       0x010000
#define STASDR_XB_CSEL     0x040000
#define STASDR_XB_DOUT     0x100000
#define STASDR_XB_SCLK     0x400000

int xb300_attach(struct stasdr *dev) {
    int status;
    uint32_t val;

    val = STASDR_XB_TX_LED | STASDR_XB_RX_LED | STASDR_XB_TRX_MASK;
    val |= STASDR_XB_PA_EN | STASDR_XB_LNA_ENn;
    val |= STASDR_XB_CSEL  | STASDR_XB_SCLK | STASDR_XB_CS;

    if ((status = dev->backend->expansion_gpio_dir_write(dev, 0xffffffff, val)))
        return status;

    val = STASDR_XB_CS | STASDR_XB_LNA_ENn;
    if ((status = dev->backend->expansion_gpio_write(dev, 0xffffffff, val)))
        return status;

    return status;
}

void xb300_detach(struct stasdr *dev)
{
}

int xb300_enable(struct stasdr *dev, bool enable)
{
    int status;
    uint32_t val;
    float pwr;

    val = STASDR_XB_CS | STASDR_XB_CSEL | STASDR_XB_LNA_ENn;
    if ((status = dev->backend->expansion_gpio_write(dev, 0xffffffff, val)))
        return status;

    status = xb300_get_output_power(dev, &pwr);

    return status;
}

int xb300_init(struct stasdr *dev)
{
    int status;

    log_verbose( "Setting TRX path to TX\n" );
    status = xb300_set_trx(dev, STASDR_XB300_TRX_TX);
    if (status != 0) {
        return status;
    }

    return 0;
}

int xb300_set_trx(struct stasdr *dev, stasdr_xb300_trx trx)
{
    int status;
    uint32_t val;

    status = dev->backend->expansion_gpio_read(dev, &val);
    if (status != 0) {
        return status;
    }

    val &= ~(STASDR_XB_TRX_MASK);

    switch (trx) {
        case STASDR_XB300_TRX_RX:
            val |= STASDR_XB_TRX_RXn;
            break;

        case STASDR_XB300_TRX_TX:
            val |= STASDR_XB_TRX_TXn;
            break;

        case STASDR_XB300_TRX_UNSET:
            break;

        default:
            log_debug("Invalid TRX option: %d\n", trx);
            return STASDR_ERR_INVAL;
    }

    status = dev->backend->expansion_gpio_write(dev, 0xffffffff, val);
    return status;
}

int xb300_get_trx(struct stasdr *dev, stasdr_xb300_trx *trx)
{
    int status;
    uint32_t val;

    *trx = STASDR_XB300_TRX_INVAL;

    status = dev->backend->expansion_gpio_read(dev, &val);
    if (status != 0) {
        return status;
    }

    val &= STASDR_XB_TRX_MASK;

    if (!val) {
        *trx = STASDR_XB300_TRX_UNSET;
    } else {
        *trx = (val & STASDR_XB_TRX_RXn) ? STASDR_XB300_TRX_RX : STASDR_XB300_TRX_TX;
    }

    /* Sanity check */
    switch (*trx) {
        case STASDR_XB300_TRX_TX:
        case STASDR_XB300_TRX_RX:
        case STASDR_XB300_TRX_UNSET:
            break;

        default:
            log_debug("Read back invalid TRX setting value: %d\n", *trx);
            status = STASDR_ERR_INVAL;
    }

    return status;
}

int xb300_set_amplifier_enable(struct stasdr *dev,
                               stasdr_xb300_amplifier amp, bool enable) {
    int status;
    uint32_t val;

    status = dev->backend->expansion_gpio_read(dev, &val);
    if (status != 0) {
        return status;
    }

    switch (amp) {
        case STASDR_XB300_AMP_PA:
            if (enable) {
                val |= STASDR_XB_TX_LED;
                val |= STASDR_XB_PA_EN;
            } else {
                val &= ~STASDR_XB_TX_LED;
                val &= ~STASDR_XB_PA_EN;
            }
            break;

        case STASDR_XB300_AMP_LNA:
            if (enable) {
                val |= STASDR_XB_RX_LED;
                val &= ~STASDR_XB_LNA_ENn;
            } else {
                val &= ~STASDR_XB_RX_LED;
                val |= STASDR_XB_LNA_ENn;
            }
            break;

        case STASDR_XB300_AMP_PA_AUX:
            if (enable) {
                val |= STASDR_XB_AUX_EN;
            } else {
                val &= ~STASDR_XB_AUX_EN;
            }
            break;

        default:
            log_debug("Invalid amplifier selection: %d\n", amp);
            return STASDR_ERR_INVAL;
    }

    status = dev->backend->expansion_gpio_write(dev, 0xffffffff, val);

    return status;
}

int xb300_get_amplifier_enable(struct stasdr *dev,
                               stasdr_xb300_amplifier amp, bool *enable)
{
    int status;
    uint32_t val;

    *enable = false;

    status = dev->backend->expansion_gpio_read(dev, &val);
    if (status != 0) {
        return status;
    }

    switch (amp) {
        case STASDR_XB300_AMP_PA:
            *enable = (val & STASDR_XB_PA_EN);
            break;

        case STASDR_XB300_AMP_LNA:
            *enable = !(val & STASDR_XB_LNA_ENn);
            break;

        case STASDR_XB300_AMP_PA_AUX:
            *enable = (val & STASDR_XB_AUX_EN);
            break;

        default:
            log_debug("Read back invalid amplifier setting: %d\n", amp);
            status = STASDR_ERR_INVAL;
    }

    return status;
}

int xb300_get_output_power(struct stasdr *dev, float *pwr)
{
    uint32_t val, rval;
    int i;
    int ret = 0;
    int status;
    float volt, volt2, volt3, volt4;

    status = dev->backend->expansion_gpio_read(dev, &val);
    if (status) {
        return status;
    }

    val &= ~(STASDR_XB_CS | STASDR_XB_SCLK | STASDR_XB_CSEL);

    status = dev->backend->expansion_gpio_write(dev, 0xffffffff, STASDR_XB_SCLK | val);
    if (status) {
        return status;
    }

    status = dev->backend->expansion_gpio_write(dev, 0xffffffff, STASDR_XB_CS | STASDR_XB_SCLK | val);
    if (status) {
        return status;
    }

    for (i = 1; i <= 14; i++) {
        status = dev->backend->expansion_gpio_write(dev, 0xffffffff, val);
        if (status) {
            return status;
        }

        status = dev->backend->expansion_gpio_write(dev, 0xffffffff, STASDR_XB_SCLK | val);
        if (status) {
            return status;
        }

        status = dev->backend->expansion_gpio_read(dev, &rval);
        if (status) {
            return status;
        }

        if (i >= 2 && i <= 11) {
            ret |= (!!(rval & STASDR_XB_DOUT)) << (11 - i);
        }
    }

    volt = (1.8f/1024.0f) * ret;
    volt2 = volt  * volt;
    volt3 = volt2 * volt;
    volt4 = volt3 * volt;

    *pwr =  -503.933f  * volt4 +
            1409.489f  * volt3 -
            1487.84f   * volt2 +
             722.9793f * volt  -
             114.7529f;

    return 0;

}
