/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup cpu_native
 * @brief   Access to the initialization functions on PowerPC Macs
 *
 * The linker for PowerPC doesn't provide section boundary symbols. The main
 * executable is never relocated there, so no slide has to be added.
 */

#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Get the first initialization function or the end of the array
 *
 * @param[in]   end     get the end instead of the start
 */
static inline init_func_t *_init_array_get(bool end)
{
    uint32_t size = 0;
    char *start = getsectdatafromheader(&_mh_execute_header, "__DATA", "__mod_init_func", &size);
    return (init_func_t *)(uintptr_t)(start + (end ? size : 0));
}

#define __init_array_start  (*_init_array_get(false))   /**< first function */
#define __init_array_end    (*_init_array_get(true))    /**< end of the array */

#ifdef __cplusplus
}
#endif
