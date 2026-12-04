/**
 * @file xb.h
 *
 * @brief XB-200 support
 *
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
#ifndef EXPANSION_XB200_H_
#define EXPANSION_XB200_H_

#include <stdbool.h>

#include <libstasdr.h>

#include "board/board.h"

int xb200_attach(struct stasdr *dev);
void xb200_detach(struct stasdr *dev);
int xb200_enable(struct stasdr *dev, bool enable);
int xb200_init(struct stasdr *dev);

/**
 * Select an XB-200 filterbank
 *
 * @param       dev     Device handle
 * @param[in]   ch      Channel
 * @param[in]   filter  XB200 filterbank
 *
 * @return 0 on success, STASDR_ERR_* value on failure
 */
int xb200_set_filterbank(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_xb200_filter filter);

/**
 * Select an appropriate filterbank, based upon the specified frequency
 *
 * @param       dev         Device handle
 * @param[in]   ch          Channel
 * @param[in]   frequency   Frequency
 *
 * @return 0 on success, STASDR_ERR_* value on failure
 */
int xb200_auto_filter_selection(struct stasdr *dev,
                                stasdr_channel ch,
                                uint64_t frequency);

/**
 * Get the current selected XB-200 filterbank
 *
 * @param       dev        Device handle
 * @param[in]   ch         Channel
 * @param[out]  filter     Pointer to filterbank, only updated if return value
 *                          is 0.
 *
 * @return 0 on success, STASDR_ERR_* value on failure
 */
int xb200_get_filterbank(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_xb200_filter *filter);
/**
 * Configure the XB-200 signal path
 *
 * @param       dev         Device handle
 * @param[in]   ch          Channel
 * @param[in]   path        Desired XB-200 signal path
 *
 * @return 0 on success, STASDR_ERR_* value on failure
 */
int xb200_set_path(struct stasdr *dev,
                   stasdr_channel ch,
                   stasdr_xb200_path path);

/**
 * Get the current XB-200 signal path
 *
 * @param       dev         Device handle
 * @param[in]   ch          Channel
 * @param[out]  path        Pointer to XB200 signal path
 *
 * @return 0 on success, value from \ref RETCODES list on failure
 */
int xb200_get_path(struct stasdr *dev,
                   stasdr_channel ch,
                   stasdr_xb200_path *path);

#endif
