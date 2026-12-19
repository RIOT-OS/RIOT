/*
 * SPDX-FileCopyrightText: 2026 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     boards_common_cc26xx_cc13xx
 * @{
 *
 * @file
 * @brief       EUI providers found on the board
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */

#include "cc26xx_cc13xx_eui64.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    EUI sources on the board
 *          IEEE address of the MCU, for its radio
 * @{
 */
#define EUI64_PROVIDER_FUNC   cc26xx_cc13xx_get_eui64
#define EUI64_PROVIDER_TYPE   NETDEV_CC26XX_CC13XX
#define EUI64_PROVIDER_INDEX  0
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
