/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2018 Nuand LLC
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
#ifndef FPGA_COMMON_AD936X_HELPERS_H_
#define FPGA_COMMON_AD936X_HELPERS_H_

#ifdef STASDR_NIOS_BUILD
#include "devices.h"
#endif  // STASDR_NIOS_BUILD

#if !defined(STASDR_NIOS_BUILD) || defined(STASDR_NIOS_LIBAD936X)

#if !defined(STASDR_NIOS_BUILD) && !defined(STASDR_NIOS_PC_SIMULATION)
#include <libstasdr.h>
#else
#include "libstasdr_nios_compat.h"
#endif

#include "ad936x.h"

/**
 * @brief       Retrieve current value in TX attenuation cache.
 *
 * @param       phy     RFIC handle
 * @param[in]   ch      Channel
 *
 * @return      Cached attenuation value
 */
uint32_t txmute_get_cached(struct ad9361_rf_phy *phy, stasdr_channel ch);

/**
 * @brief       Save a new value to the TX attenuation cache.
 *
 * @param       phy     RFIC handle
 * @param[in]   ch      Channel
 * @param[in]   atten   Attenuation
 *
 * @return      0 on success, value from \ref RETCODES list on failure
 */
int txmute_set_cached(struct ad9361_rf_phy *phy,
                      stasdr_channel ch,
                      uint32_t atten);

/**
 * @brief       Get the transmit mute state
 *
 * @param       phy     RFIC handle
 * @param[in]   ch      Channel
 * @param[out]  state   Mute state: true for muted, false for unmuted
 *
 * @return      0 on success, value from \ref RETCODES list on failure
 */
int txmute_get(struct ad9361_rf_phy *phy, stasdr_channel ch, bool *state);

/**
 * @brief       Sets the transmit mute.
 *
 * If muted, the TX attenuation will be set to maximum to reduce leakage
 * as much as possible.
 *
 * When unmuted, TX attenuation will be restored to its previous value.
 *
 * @param       phy     RFIC handle
 * @param[in]   ch      Channel
 * @param[in]   state   Mute state: true for muted, false for unmuted
 *
 * @return      0 on success, value from \ref RETCODES list on failure
 */
int txmute_set(struct ad9361_rf_phy *phy, stasdr_channel ch, bool state);

/**
 * @brief       Set AD9361 RFIC RF port
 *
 * @param       phy     RFIC handle
 * @param[in]   ch      Channel
 * @param[in]   enabled True if the channel is enabled, false otherwise
 * @param[in]   freq    Frequency
 *
 * @return      0 on success, value from \ref RETCODES list on failure
 */
int set_ad9361_port_by_freq(struct ad9361_rf_phy *phy,
                            stasdr_channel ch,
                            bool enabled,
                            stasdr_frequency freq);

/**
 * @brief       Translate stasdr_gain_mode to rf_gain_ctrl_mode
 *
 * @param[in]   gainmode    The libstasdr gainmode
 * @param[out]  ok          True if return value is valid, false otherwise
 *
 * @return      rf_gain_ctrl_mode
 */
enum rf_gain_ctrl_mode gainmode_stasdr_to_ad9361(stasdr_gain_mode gainmode,
                                                  bool *ok);

/**
 * @brief       Translate rf_gain_ctrl_mode to stasdr_gain_mode
 *
 * @param[in]   gainmode    The RFIC gainmode
 * @param[out]  ok          True if return value is valid, false otherwise
 *
 * @return      stasdr_gain_mode
 */
stasdr_gain_mode gainmode_ad9361_to_stasdr(enum rf_gain_ctrl_mode gainmode,
                                             bool *ok);

#endif  // !defined(STASDR_NIOS_BUILD) || defined(STASDR_NIOS_LIBAD936X)
#endif  // FPGA_COMMON_AD936X_HELPERS_H_
