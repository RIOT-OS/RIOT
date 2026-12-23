/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     boards_msp_exp430fr5994
 * @{
 *
 * @file
 * @brief       Peripheral configuration of the TI MSP-EXP430FR5994 LaunchPad
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include "macros/units.h"
#include "periph_cpu.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Clock configuration
 *
 * The CPU runs at 16 MHz from the DCO, the peripherals at 8 MHz, so that the
 * timer can be divided to exactly 1 MHz. The auxiliary clock is sourced by
 * the 32.768 kHz watch crystal.
 */
static const msp430_clock_params_t clock_params = {
    .target_dco_frequency = MSP430_DCO_FREQ_16MHZ,
    .lfxt_frequency = 32768,
    .main_clock_source = MAIN_CLOCK_SOURCE_DCOCLK,
    .submain_clock_source = SUBMAIN_CLOCK_SOURCE_DCOCLK,
    .auxiliary_clock_source = AUXILIARY_CLOCK_SOURCE_LFXTCLK,
    .main_clock_divider = CLOCK_DIVIDE_BY_1,
    .submain_clock_divider = CLOCK_DIVIDE_BY_2,
    .auxiliary_clock_divider = CLOCK_DIVIDE_BY_1,
};

#define CLOCK_CORECLOCK     MHZ(16)     /**< CPU clock frequency */

/**
 * @name    Timer configuration
 * @{
 */
/**
 * @brief   Timer configuration
 */
static const timer_conf_t timer_conf[] = {
    {
        .timer = &TIMER_A,
        .irq_flags = &TIMER_A_IRQFLAGS,
        .clock_source = TIMER_CLOCK_SOURCE_SUBMAIN_CLOCK,
    },
    {
        .timer = &TIMER_B,
        .irq_flags = &TIMER_B_IRQFLAGS,
        .clock_source = TIMER_CLOCK_SOURCE_AUXILIARY_CLOCK,
    }
};
#define TIMER_NUMOF       ARRAY_SIZE(timer_conf)  /**< Number of timers available */

#define TIMER0_ISR_CC0    (TIMER0_A0_VECTOR)  /**< IRQ vector for channel 0 of TIMER_DEV(0) */
#define TIMER0_ISR_CCX    (TIMER0_A1_VECTOR)  /**< IRQ vector for channels !=0 of TIMER_DEV(0) */
#define TIMER1_ISR_CC0    (TIMER0_B0_VECTOR)  /**< IRQ vector for channel 0 of TIMER_DEV(1) */
#define TIMER1_ISR_CCX    (TIMER0_B1_VECTOR)  /**< IRQ vector for channels !=0 of TIMER_DEV(1) */
/** @} */

/**
 * @name    UART configuration
 * @{
 */
/**
 * @brief   UART configuration
 */
static const uart_conf_t uart_config[] = {
    {
        /* backchannel UART via the eZ-FET debugger */
        .dev = &EUSCI_A0,
        .rxd = GPIO_PIN(P2, 1),
        .txd = GPIO_PIN(P2, 0),
        .func = MSP430_GPIO_FUNC_SECONDARY,
    },
};

#define UART0_RX_ISR        EUSCI_A0_VECTOR     /**< RX IRQ vector of UART 0 */

#define UART_NUMOF          ARRAY_SIZE(uart_config) /**< Number of UARTs */
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
