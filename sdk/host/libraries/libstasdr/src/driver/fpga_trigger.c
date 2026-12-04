/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2016 Nuand LLC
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
#include <libstasdr.h>

#include "log.h"

#include "fpga_trigger.h"

static bool is_valid_signal(stasdr_trigger_signal signal)
{
    switch (signal) {
        case STASDR_TRIGGER_J71_4:
        case STASDR_TRIGGER_J51_1:
        case STASDR_TRIGGER_MINI_EXP_1:

        case STASDR_TRIGGER_USER_0:
        case STASDR_TRIGGER_USER_1:
        case STASDR_TRIGGER_USER_2:
        case STASDR_TRIGGER_USER_3:
        case STASDR_TRIGGER_USER_4:
        case STASDR_TRIGGER_USER_5:
        case STASDR_TRIGGER_USER_6:
        case STASDR_TRIGGER_USER_7:
            return true;

        default:
            log_debug("Invalid trigger signal: %d\n", signal);
            return false;
    }
}

int fpga_trigger_read(struct stasdr *dev, stasdr_channel ch,
                      stasdr_trigger_signal signal, uint8_t *regval)
{
    if (ch != STASDR_CHANNEL_RX(0) && ch != STASDR_CHANNEL_TX(0))
        return STASDR_ERR_INVAL;

    if (!is_valid_signal(signal))
        return STASDR_ERR_INVAL;

    return dev->backend->read_trigger(dev, ch, signal, regval);
}

int fpga_trigger_write(struct stasdr *dev, stasdr_channel ch,
                       stasdr_trigger_signal signal, uint8_t regval)
{
    if (ch != STASDR_CHANNEL_RX(0) && ch != STASDR_CHANNEL_TX(0))
        return STASDR_ERR_INVAL;

    if (!is_valid_signal(signal))
        return STASDR_ERR_INVAL;

    return dev->backend->write_trigger(dev, ch, signal, regval);
}

int fpga_trigger_init(struct stasdr *dev, stasdr_channel ch,
                      stasdr_trigger_signal signal,
                 struct stasdr_trigger *trigger)

{
    int status;
    uint8_t regval;

    trigger->options = 0;

    status = fpga_trigger_read(dev, ch, signal, &regval);
    if (status != 0) {
        trigger->channel = STASDR_CHANNEL_INVALID;
        trigger->role   = STASDR_TRIGGER_ROLE_INVALID;
        trigger->signal = STASDR_TRIGGER_INVALID;
        return status;
    }

    if ((regval & STASDR_TRIGGER_REG_MASTER) != 0) {
        trigger->role = STASDR_TRIGGER_ROLE_MASTER;
    } else {
        trigger->role = STASDR_TRIGGER_ROLE_SLAVE;
    }

    trigger->channel = ch;
    trigger->signal = signal;

    return 0;
}

int fpga_trigger_arm(struct stasdr *dev,
                     const struct stasdr_trigger *trigger, bool arm)
{
    int status;
    uint8_t regval;

    status = fpga_trigger_read(dev, trigger->channel, trigger->signal, &regval);
    if (status != 0) {
        return status;
    }

    /* Reset any previous fire request */
    regval &= ~STASDR_TRIGGER_REG_FIRE;

    if (arm) {
        regval |= STASDR_TRIGGER_REG_ARM;
    } else {
        regval &= ~STASDR_TRIGGER_REG_ARM;
    }

    switch (trigger->role) {
        case STASDR_TRIGGER_ROLE_MASTER:
            regval |= STASDR_TRIGGER_REG_MASTER;
            break;

        case STASDR_TRIGGER_ROLE_SLAVE:
            regval &= ~STASDR_TRIGGER_REG_MASTER;
            break;

        case STASDR_TRIGGER_ROLE_DISABLED:
            regval = 0;
            break;

        default:
            log_debug("Invalid trigger role: %d\n", trigger->role);
            return STASDR_ERR_INVAL;
    }

    status = fpga_trigger_write(dev, trigger->channel, trigger->signal, regval);

    return status;
}

int fpga_trigger_fire(struct stasdr *dev,
                      const struct stasdr_trigger *trigger)
{
    int status;
    uint8_t regval;

    status = fpga_trigger_read(dev, trigger->channel, trigger->signal, &regval);
    if (status != 0) {
        return status;
    }

    regval |= STASDR_TRIGGER_REG_FIRE;
    status = fpga_trigger_write(dev, trigger->channel, trigger->signal, regval);

    return status;
}

int fpga_trigger_state(struct stasdr *dev, const struct stasdr_trigger *trigger,
                       bool *is_armed, bool *fired, bool *fire_requested)
{
    int status;
    uint8_t regval;

    status = fpga_trigger_read(dev, trigger->channel, trigger->signal, &regval);
    if (status != 0) {
        *fired = false;
        return status;
    }

    if (is_armed != NULL) {
        *is_armed = (regval & STASDR_TRIGGER_REG_ARM) != 0;
    }

    if (fired != NULL) {
        /* Signal is active-low */
        *fired = (regval & STASDR_TRIGGER_REG_LINE) == 0;
    }

    if (fire_requested != NULL) {
        if (trigger->role == STASDR_TRIGGER_ROLE_MASTER) {
            *fire_requested = (regval & STASDR_TRIGGER_REG_FIRE) != 0;
        } else {
            *fire_requested = false;
        }
    }

    return status;
}

