/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup    boards_nrf54lm20dk
 * @{
 *
 * @file
 * @brief       Peripheral configuration for the nRF54LM20 DK
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 */

#include "periph_cpu.h"

#include "board.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name   Timer configuration
 * @{
 */
static const timer_conf_t timer_config[] = {
    {
        .dev      = NRF_TIMER20,
        .channels = 5,
        .bitmode  = TIMER_BITMODE_BITMODE_32Bit,
        .irqn     = TIMER20_IRQn
    },
    {
        .dev      = NRF_TIMER21,
        .channels = 5,
        .bitmode  = TIMER_BITMODE_BITMODE_32Bit,
        .irqn     = TIMER21_IRQn
    },
};

#define TIMER_0_ISR         isr_timer20 /**< Timer0 IRQ */
#define TIMER_1_ISR         isr_timer21 /**< Timer1 IRQ */

#define TIMER_NUMOF         ARRAY_SIZE(timer_config) /**< Timer configuration NUMOF */
/** @} */

/**
 * @name    UART configuration
 *
 * UARTE30 is connected to the first virtual COM port of the on-board J-Link
 * debugger and is used for stdio. UARTE20 is connected to the second virtual
 * COM port and is available as secondary UART.
 * @{
 */
static const uart_conf_t uart_config[] = {
    {
        .dev        = NRF_UARTE30,
        .rx_pin     = GPIO_PIN(0, 7),
        .tx_pin     = GPIO_PIN(0, 6),
#ifdef MODULE_PERIPH_UART_HW_FC
        .rts_pin    = GPIO_PIN(0, 8),
        .cts_pin    = GPIO_PIN(0, 9),
#endif
        .irqn       = SERIAL30_IRQn,
    },
    {
        .dev        = NRF_UARTE20,
        .rx_pin     = GPIO_PIN(1, 17),
        .tx_pin     = GPIO_PIN(1, 16),
#ifdef MODULE_PERIPH_UART_HW_FC
        .rts_pin    = GPIO_PIN(1, 18),
        .cts_pin    = GPIO_PIN(1, 19),
#endif
        .irqn       = SERIAL20_IRQn,
    },
};

#define UART_0_ISR          isr_serial30 /**< UART0 IRQ */
#define UART_1_ISR          isr_serial20 /**< UART1 IRQ */

#define UART_NUMOF          ARRAY_SIZE(uart_config) /**< UART configuration NUMOF */
/** @} */

/**
 * @name    SPI configuration
 *
 * SPIM22 is routed to the expansion board header.
 * @{
 */
static const spi_conf_t spi_config[] = {
    {
        .dev  = NRF_SPIM22,
        .sclk = GPIO_PIN(3, 3),
        .mosi = GPIO_PIN(3, 0),
        .miso = GPIO_PIN(3, 1),
    }
};

#define SPI_0_ISR           isr_serial22 /**< SPI0 IRQ */

#define SPI_NUMOF           ARRAY_SIZE(spi_config) /**< SPI configuration NUMOF */
/** @} */

/**
 * @name   PWM configuration
 *
 * The PWM2x instances can only drive pins of ports P1 and P3, all LEDs are
 * connected to port P1.
 * @{
 */
static const pwm_conf_t pwm_config[] = {
    {
        .dev = NRF_PWM20,
        .pin = {
            LED0_PIN,
            LED1_PIN,
            LED2_PIN,
            LED3_PIN
        }
    },
};

#define PWM_NUMOF           ARRAY_SIZE(pwm_config) /**< PWM configuration NUMOF */
/** @} */

/**
 * @name    Real time counter configuration
 *
 * The RTT is based on the GRTC, a 52-bit counter with a fixed frequency of
 * 1 MHz (the lower 32 bit are exposed by the driver).
 * @{
 */
#define RTT_MAX_VALUE       (0xffffffff)         /**< 32bit of the 52bit counter */
#define RTT_CLOCK_FREQUENCY (1000000U)           /**< in Hz, SYSCOUNTER frequency */
#define RTT_MAX_FREQUENCY   (1000000U)           /**< in Hz, no prescaler available */
#define RTT_MIN_FREQUENCY   (1000000U)           /**< in Hz, no prescaler available */
#define RTT_MIN_OFFSET      (2U)                 /**< in ticks, from tests/periph/rtt_min */

#ifndef RTT_FREQUENCY
#  define RTT_FREQUENCY     (1000000U)           /**< in Hz, fixed by hardware */
#endif
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
