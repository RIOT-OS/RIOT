/*
 * SPDX-FileCopyrightText: 2017 Inria
 * SPDX-FileCopyrightText: 2017 Inria Chile
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     drivers_sx127x
 * @{
 * @file
 * @brief       Default configuration for SX127X driver
 *
 * @author      José Ignacio Alamos <jose.alamos@inria.cl>
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include "board.h"
#include "sx127x.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    Set default configuration parameters for the SX127X driver
 *          Pins are adapted to STM32 Nucleo-64 boards.
 * @{
 */
#ifndef SX127X_PARAM_SPI
#define SX127X_PARAM_SPI                    (SPI_DEV(0))
#endif

#ifndef SX127X_PARAM_SPI_NSS
#define SX127X_PARAM_SPI_NSS                GPIO_PIN(1, 6)       /* D10 */
#endif

#ifndef SX127X_PARAM_RESET
#define SX127X_PARAM_RESET                  GPIO_PIN(0, 0)       /* A0 */
#endif

#ifndef SX127X_PARAM_DIO0
#define SX127X_PARAM_DIO0                   GPIO_PIN(0, 10)      /* D2 */
#endif

#ifndef SX127X_PARAM_DIO1
#define SX127X_PARAM_DIO1                   GPIO_PIN(1, 3)       /* D3 */
#endif

#ifndef SX127X_PARAM_DIO2
#define SX127X_PARAM_DIO2                   GPIO_PIN(1, 5)       /* D4 */
#endif

#ifndef SX127X_PARAM_DIO3
#define SX127X_PARAM_DIO3                   GPIO_PIN(1, 4)       /* D5 */
#endif

#ifndef SX127X_PARAM_PASELECT
#  define SX127X_PARAM_PASELECT                            \
    ((IS_ACTIVE(SX127X_HAS_RFO_PIN)      ? SX127X_PA_RFO   : 0) | \
     (IS_ACTIVE(SX127X_HAS_PA_BOOST_PIN) ? SX127X_PA_BOOST : 0))
#endif

#ifndef SX127X_PARAM_TX_SWITCH
#  ifdef ARDUINO_PIN_A4
#    define SX127X_PARAM_TX_SWITCH              ARDUINO_PIN_A4
#  else
#    define SX127X_PARAM_TX_SWITCH              GPIO_UNDEF
#  endif
#endif

#ifndef SX127X_PARAM_RX_SWITCH
#  ifdef ARDUINO_PIN_A4
#    define SX127X_PARAM_RX_SWITCH              ARDUINO_PIN_A4
#  else
#    define SX127X_PARAM_RX_SWITCH              GPIO_UNDEF
#  endif
#endif

#ifndef SX127X_PARAMS
#if IS_USED(MODULE_SX127X_TX_SWITCH) || IS_USED(MODULE_SX127X_RX_SWITCH)
#  define SX127X_PARAMS             { .spi            = SX127X_PARAM_SPI,          \
                                      .nss_pin        = SX127X_PARAM_SPI_NSS,      \
                                      .reset_pin      = SX127X_PARAM_RESET,        \
                                      .dio0_pin       = SX127X_PARAM_DIO0,         \
                                      .dio1_pin       = SX127X_PARAM_DIO1,         \
                                      .dio2_pin       = SX127X_PARAM_DIO2,         \
                                      .dio3_pin       = SX127X_PARAM_DIO3,         \
                                      .rx_switch_pin  = SX127X_PARAM_RX_SWITCH,    \
                                      .tx_switch_pin  = SX127X_PARAM_TX_SWITCH,    \
                                      .paselect       = SX127X_PARAM_PASELECT }
#else
#define SX127X_PARAMS               { .spi       = SX127X_PARAM_SPI,          \
                                      .nss_pin   = SX127X_PARAM_SPI_NSS,      \
                                      .reset_pin = SX127X_PARAM_RESET,        \
                                      .dio0_pin  = SX127X_PARAM_DIO0,         \
                                      .dio1_pin  = SX127X_PARAM_DIO1,         \
                                      .dio2_pin  = SX127X_PARAM_DIO2,         \
                                      .dio3_pin  = SX127X_PARAM_DIO3,         \
                                      .paselect  = SX127X_PARAM_PASELECT }
#endif
#endif
/**@}*/

/**
 * @brief   SX127X configuration
 */
static const sx127x_params_t sx127x_params[] =
{
    SX127X_PARAMS
};

#ifdef __cplusplus
}
#endif

/** @} */
