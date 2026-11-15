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
 * @brief       Peripheral configuration for the network core of the nRF5340DK
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include "periph_cpu.h"

#include "board.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    Timer configuration
 *
 * TIMER0 is left to the radio stacks.
 * @{
 */
static const timer_conf_t timer_config[] = {
    {
        .dev      = NRF_TIMER1_NS,
        /* TIMER_CHANNEL_NUMOF of the 8 channels, the last one is used for
         * timer_read() */
        .channels = 5,
        .bitmode  = TIMER_BITMODE_BITMODE_32Bit,
        .irqn     = TIMER1_IRQn
    },
};

#define TIMER_0_ISR         isr_timer1 /**< Timer1 IRQ */

#define TIMER_NUMOF         ARRAY_SIZE(timer_config) /**< Timer configuration NUMOF */
/** @} */

/**
 * @name    UART configuration
 *
 * The second virtual COM port of the on-board debugger, the application
 * core uses the first one. The application core hands the pins over to the
 * network core, see the nrf5340dk-app board.
 * @{
 */
static const uart_conf_t uart_config[] = {
    {
        .dev        = NRF_UARTE0_NS,
        .rx_pin     = GPIO_PIN(0, 22),
        .tx_pin     = GPIO_PIN(0, 20),
#ifdef MODULE_PERIPH_UART_HW_FC
        .rts_pin    = GPIO_UNDEF,
        .cts_pin    = GPIO_UNDEF,
#endif
        .irqn       = SERIAL0_IRQn,
    },
};

#define UART_NUMOF          ARRAY_SIZE(uart_config) /**< UART configuration NUMOF */
/** @} */

/**
 * @name    RTT configuration
 *
 * RTC0 is left to the radio stacks.
 * @{
 */
#ifndef RTT_DEV
#  define RTT_DEV           (1)                 /**< NRF_RTC1_NS */
#endif

#define RTT_MAX_VALUE       (0x00ffffff)         /**< 24bit */
#define RTT_MAX_FREQUENCY   (32768U)             /**< in Hz */
#define RTT_MIN_FREQUENCY   (8U)                 /**< in Hz */
#define RTT_CLOCK_FREQUENCY (32768U)             /**< in Hz, LFCLK*/

#ifndef RTT_FREQUENCY
#  define RTT_FREQUENCY     (1024U)              /**< in Hz */
#endif
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
