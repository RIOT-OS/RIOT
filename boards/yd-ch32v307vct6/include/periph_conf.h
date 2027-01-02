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
 * @name    I2C configuration
 * @{
 */
#ifndef CONFIG_BOARD_I2C2
#define CONFIG_BOARD_I2C2   1   /**< I2C2 shares PB10/PB11 with USART3 */
#endif

static const i2c_conf_t i2c_config[] = {
    {
        .dev = I2C1,
        .speed = I2C_SPEED_NORMAL,
        .remap = 0
    }, /* PB6, PB7 */
#if CONFIG_BOARD_I2C2
    {
        .dev = I2C2,
        .speed = I2C_SPEED_NORMAL,
        .remap = 0
    }, /* PB10, PB11 */
#endif
};

#define I2C_NUMOF           ARRAY_SIZE(i2c_config)
/** @} */

/**
 * @name    SPI configuration (SCK, MISO, MOSI)
 * @{
 */
#ifndef CONFIG_BOARD_SPI3
#define CONFIG_BOARD_SPI3   0   /**< Remapped SPI3 shares PC10-PC12 with microSD */
#endif

static const spi_conf_t spi_config[] = {
    {
        .dev = SPI1,
        .rcc_mask = RCC_SPI1EN,
        .bus = APB2,
        .remap = 0
    }, /* PA5, PA6, PA7 */
    {
        .dev = SPI2,
        .rcc_mask = RCC_SPI2EN,
        .bus = APB1,
        .remap = 0
    }, /* PB13, PB14, PB15 */
#if CONFIG_BOARD_SPI3
    {
        .dev = SPI3,
        .rcc_mask = RCC_SPI3EN,
        .bus = APB1,
        .remap = 1
    }, /* PC10, PC11, PC12 */
#endif
};

#define SPI_NUMOF           ARRAY_SIZE(spi_config)
/** @} */

/**
 * @name    General-purpose timer configuration
 * @{
 */
static const timer_conf_t timer_config[] = {
    {
        .dev = TIM2,
        .rcc_mask = RCC_TIM2EN,
        .bus = APB1,
        .irqn = TIM2_IRQn
    },
    {
        .dev = TIM3,
        .rcc_mask = RCC_TIM3EN,
        .bus = APB1,
        .irqn = TIM3_IRQn
    },
    {
        .dev = TIM4,
        .rcc_mask = RCC_TIM4EN,
        .bus = APB1,
        .irqn = TIM4_IRQn
    },
    {
        .dev = TIM5,
        .rcc_mask = RCC_TIM5EN,
        .bus = APB1,
        .irqn = TIM5_IRQn
    },
    {
        .dev = TIM1,
        .rcc_mask = RCC_TIM1EN,
        .bus = APB2,
        .irqn = TIM1_CC_IRQn
    },
};

#define TIMER_NUMOF         ARRAY_SIZE(timer_config)
#define TIMER_0_MAX_VALUE   UINT16_MAX
#define TIMER_1_MAX_VALUE   UINT16_MAX
#define TIMER_2_MAX_VALUE   UINT16_MAX
#define TIMER_3_MAX_VALUE   UINT16_MAX
#define TIMER_4_MAX_VALUE   UINT16_MAX
/** @} */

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
        .remap = 0,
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
        .remap = 0,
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
        .remap = 0,
    },
};

#define UART_NUMOF          ARRAY_SIZE(uart_config)
/** @} */
