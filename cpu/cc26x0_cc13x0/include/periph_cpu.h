/*
 * SPDX-FileCopyrightText: 2016 Leon George
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_cc26x0_cc13x0
 * @{
 *
 * @file
 * @brief           CPU specific definitions for internal peripheral handling
 *
 * @author          Leon M. George <leon@georgemail.de>
 */

#include "periph_cpu_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Ticks that an alarm has to be ahead, the event of a nearer one can
 *          be lost (SWCU117I section 14.2.3.1)
 */
#define RTT_MIN_OFFSET      (4U)

#ifdef __cplusplus
}
#endif

/** @} */
