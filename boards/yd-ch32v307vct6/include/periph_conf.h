/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         boards_yd-ch32v307vct6
 * @brief           Board configuration for the YD-CH32V307VCT6
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "macros/units.h"

/**
 * @name    Clock configuration
 * @{
 */
#ifndef CONFIG_BOARD_HAS_HSE
#define CONFIG_BOARD_HAS_HSE    1       /**< Prefer the external crystal over HSI */
#endif

#ifndef CONFIG_CLOCK_HSE
#define CONFIG_CLOCK_HSE        MHZ(8)  /**< External crystal frequency in Hz */
#endif

#if CONFIG_BOARD_HAS_HSE
#define CLOCK_INPUT             CONFIG_CLOCK_HSE
#else
#define CLOCK_INPUT             MHZ(8)  /**< Internal oscillator */
#endif

#ifndef CLOCK_CORECLOCK
#define CLOCK_CORECLOCK         MHZ(144)  /**< Target core frequency in Hz */
#endif

#define CLOCK_AHB               CLOCK_CORECLOCK  /**< HCLK = SYSCLK */
#define CLOCK_APB2              CLOCK_AHB        /**< PCLK2 = HCLK */
#if CLOCK_CORECLOCK == CLOCK_INPUT
#define CLOCK_APB1              CLOCK_AHB        /**< Direct HSI or HSE */
#else
#define CLOCK_APB1              (CLOCK_AHB / 2)  /**< PLL operation */
#endif
/** @} */

#include "container.h"
#include "periph_cpu.h"

/**
 * @name    UART configuration
 * @{
 */
static const uart_conf_t uart_config[] = {
    {
        .dev = USART1,
        .tx_port = GPIOA,
        .rx_port = GPIOA,
        .rcc_mask = RCC_USART1EN,
        .bus = APB2,
        .irqn = USART1_IRQn,
        .tx_pin = 9,
        .rx_pin = 10,
    },
    {
        .dev = USART2,
        .tx_port = GPIOA,
        .rx_port = GPIOA,
        .rcc_mask = RCC_USART2EN,
        .bus = APB1,
        .irqn = USART2_IRQn,
        .tx_pin = 2,
        .rx_pin = 3,
    },
    {
        .dev = USART3,
        .tx_port = GPIOB,
        .rx_port = GPIOB,
        .rcc_mask = RCC_USART3EN,
        .bus = APB1,
        .irqn = USART3_IRQn,
        .tx_pin = 10,
        .rx_pin = 11,
    },
};

#define UART_NUMOF          ARRAY_SIZE(uart_config)
/** @} */
