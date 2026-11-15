/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     boards_nrf5340dk-net
 * @{
 *
 * @file
 * @brief       Board specific configuration for the network core of the
 *              nRF5340DK
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include "cpu.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   System core clock speed of the network core
 */
#define CLOCK_CORECLOCK     MHZ(64)

/**
 * @name    Clock configuration
 * @{
 */
#define CLOCK_HFCLK         (CLOCK_HFCLKSRC_SRC_HFXO)  /**< HFCLK Source selection, the radio needs the crystal */
#define CLOCK_LFCLK         (CLOCK_LFCLKSRC_SRC_LFXO)  /**< LFCLK Source */
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
