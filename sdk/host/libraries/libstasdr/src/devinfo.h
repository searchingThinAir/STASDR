/**
 * @file devinfo.h
 *
 * @brief Routines for parsing and handling device identifier
 *
 * This file is part of the STA SDK.
 *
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
#ifndef DEVINFO_H_
#define DEVINFO_H_

#include <stddef.h>

/* Reserved values for stasdr_devinfo fields to indicate "undefined" */
#define DEVINFO_SERIAL_ANY "ANY"
#define DEVINFO_BUS_ANY UINT8_MAX
#define DEVINFO_ADDR_ANY UINT8_MAX
#define DEVINFO_INST_ANY UINT_MAX

struct stasdr_devinfo_list {
    struct stasdr_devinfo *elt;
    size_t num_elt;      /* Number of elements in the list */
    size_t backing_size; /* Size of backing array */
};

#include "backend/backend.h"

int probe(backend_probe_target target_device, struct stasdr_devinfo **devices);

int stasdr_get_device_list(struct stasdr_devinfo **devices);

void stasdr_free_device_list(struct stasdr_devinfo *devices);

/**
 * Do the device instances for the two provided device info structures match
 * (taking wildcards into account)?
 *
 * @param[in]   a   Device information to compare
 * @param[in]   b   Device information to compare
 *
 * @return true on match, false otherwise
 */
bool stasdr_instance_matches(const struct stasdr_devinfo *a,
                              const struct stasdr_devinfo *b);

/**
 * Do the serials for the two provided device info structures match
 * (taking wildcards into account)?
 *
 * @param[in]   a   Device information to compare
 * @param[in]   b   Device information to compare
 *
 * @return true on match, false otherwise
 */
bool stasdr_serial_matches(const struct stasdr_devinfo *a,
                            const struct stasdr_devinfo *b);

/**
 * Do the bus and addr for the two provided device info structures match
 * (taking wildcards into account)?
 *
 * @param[in]   a   Device information to compare
 * @param[in]   b   Device information to compare
 *
 * @return true on match, false otherwise
 */
bool stasdr_bus_addr_matches(const struct stasdr_devinfo *a,
                              const struct stasdr_devinfo *b);

/**
 * Create list of devinfos
 *
 * @param[in]   list    List of devinfos
 *
 * @return 0 on success, STASDR_ERR_* on failure
 */
int stasdr_devinfo_list_init(struct stasdr_devinfo_list *list);

/**
 * Get a pointer to the parent devinfo_list container of a devinfo
 *
 * @param[in]   devinfo Device info
 *
 * @return pointer to container on success, NULL on error
 */
struct stasdr_devinfo_list *stasdr_get_devinfo_list(
    struct stasdr_devinfo *devinfo);

/**
 * Add an item to our internal devinfo list
 *
 * @param[inout]    list    List to append to
 * @param[in]       info    Info to copy into the list
 *
 * @return 0 on success, STASDR_ERR_* on failure
 */
int stasdr_devinfo_list_add(struct stasdr_devinfo_list *list,
                             struct stasdr_devinfo *info);

/**
 * Fill out a device info structure based upon the provided device indentifer
 * string. If a failure occurrs, the contents of d are undefined.
 *
 * For device identifier format, see the documentation for stasdr_open
 * (in include/libstasdr.h)
 *
 * @param[in]  device_identifier   Device identifier string
 * @param[out] d                   Device info to fill in
 *
 * @return 0 on success, STASDR_ERR_* on failure
 */
int str2devinfo(const char *device_identifier, struct stasdr_devinfo *d);

#endif
