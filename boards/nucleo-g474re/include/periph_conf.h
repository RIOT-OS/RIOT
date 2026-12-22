/*
 * SPDX-FileCopyrightText: 2020 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     boards_nucleo-g474re
 * @{
 *
 * @file
 * @brief       Peripheral MCU configuration for the nucleo-g474re board
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

/* Add specific clock configuration (HSE, LSE) for this board here */
#ifndef CONFIG_BOARD_HAS_LSE
#define CONFIG_BOARD_HAS_LSE            1
#endif
/* This board provides a 24MHz HSE oscillator */
#ifndef CONFIG_BOARD_HAS_HSE
#define CONFIG_BOARD_HAS_HSE            1
#endif
/* By default, configure a 80MHz SYSCLK with PLL using HSE as input clock */
#ifndef CONFIG_CLOCK_PLL_M
#define CONFIG_CLOCK_PLL_M              (6)
#endif

#include "periph_cpu.h"
#include "clk_conf.h"
#include "cfg_i2c1_pb8_pb9.h"
#include "cfg_rtt_default.h"
#include "cfg_timer_tim5.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    ADC configuration
 *
 * The lines follow the order of the Arduino analog pins A0...A5, followed
 * by the internal lines V_REFINT and V_BAT.
 *
 * Channel numbers according to the pin definition table in the STM32G474RE
 * datasheet. Only ADC1 and ADC2 are supported by the driver, so A3 (PB0)
 * uses ADC1_IN15 instead of ADC3_IN12.
 * @{
 */
static const adc_conf_t adc_config[] = {
    { .pin = GPIO_PIN(PORT_A, 0), .dev = 0, .chan = 1 },    /* A0, ADC12_IN1 */
    { .pin = GPIO_PIN(PORT_A, 1), .dev = 0, .chan = 2 },    /* A1, ADC12_IN2 */
    { .pin = GPIO_PIN(PORT_A, 4), .dev = 1, .chan = 17 },   /* A2, ADC2_IN17 */
    { .pin = GPIO_PIN(PORT_B, 0), .dev = 0, .chan = 15 },   /* A3, ADC1_IN15 */
    { .pin = GPIO_PIN(PORT_C, 1), .dev = 0, .chan = 7 },    /* A4, ADC12_IN7 */
    { .pin = GPIO_PIN(PORT_C, 0), .dev = 0, .chan = 6 },    /* A5, ADC12_IN6 */
    { .pin = GPIO_UNDEF, .dev = 0, .chan = 18 },            /* V_REFINT, ADC1_IN18 */
    { .pin = GPIO_UNDEF, .dev = 0, .chan = 17 },            /* V_BAT/3, ADC1_IN17 */
};

/**
 * @brief   ADC line of the internal reference voltage V_REFINT
 */
#define VREFINT_ADC         ADC_LINE(6)

/**
 * @brief   ADC line of the battery voltage V_BAT
 */
#define VBAT_ADC            ADC_LINE(7)

/**
 * @brief   Number of ADC lines
 */
#define ADC_NUMOF           ARRAY_SIZE(adc_config)
/** @} */

/**
 * @name    UART configuration
 * @{
 */
static const uart_conf_t uart_config[] = {
    {
        .dev        = LPUART1,
        .rcc_mask   = RCC_APB1ENR2_LPUART1EN,
        .rx_pin     = GPIO_PIN(PORT_A, 3),
        .tx_pin     = GPIO_PIN(PORT_A, 2),
        .rx_af      = GPIO_AF12,
        .tx_af      = GPIO_AF12,
        .bus        = APB12,
        .irqn       = LPUART1_IRQn,
        .type       = STM32_LPUART,
        .clk_src    = 0, /* Use APB clock */
    },
    { /* Connected to Arduino D0/D1 */
        .dev        = USART1,
        .rcc_mask   = RCC_APB2ENR_USART1EN,
        .rx_pin     = GPIO_PIN(PORT_C, 5),
        .tx_pin     = GPIO_PIN(PORT_C, 4),
        .rx_af      = GPIO_AF7,
        .tx_af      = GPIO_AF7,
        .bus        = APB2,
        .irqn       = USART1_IRQn,
        .type       = STM32_USART,
        .clk_src    = 0, /* Use APB clock */
    },
};

#define UART_0_ISR          (isr_lpuart1)
#define UART_1_ISR          (isr_usart1)

#define UART_NUMOF          ARRAY_SIZE(uart_config)
/** @} */

/**
 * @name   SPI configuration
 * @{
 */
static const spi_conf_t spi_config[] = {
    {
        .dev            = SPI1,
        .mosi_pin       = GPIO_PIN(PORT_A, 7),  /* Arduino D11 */
        .miso_pin       = GPIO_PIN(PORT_A, 6),  /* Arduino D12 */
        .sclk_pin       = GPIO_PIN(PORT_A, 5),  /* Arduino D13 */
        .cs_pin         = GPIO_UNDEF,
        .mosi_af        = GPIO_AF5,
        .miso_af        = GPIO_AF5,
        .sclk_af        = GPIO_AF5,
        .cs_af          = GPIO_AF5,
        .rccmask        = RCC_APB2ENR_SPI1EN,
        .apbbus         = APB2,
    },
};

#define SPI_NUMOF           ARRAY_SIZE(spi_config)
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
