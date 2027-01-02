/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         cpu_common_ch32v2x_v3x
 * @brief           CH32V20x and CH32V30x peripheral definitions
 *
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "cpu.h"
#include "macros/units.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Peripheral clock buses */
typedef enum {
    APB1,   /**< Advanced Peripheral Bus 1 */
    APB2,   /**< Advanced Peripheral Bus 2 */
} bus_t;

/** @brief Encode a GPIO port (A = 0, B = 1, ...) and a pin number (0-15). */
#define GPIO_PIN(port, pin)     (((unsigned)(port) << 8) | (unsigned)(pin))

/** @brief Each supported timer has four compare channels. */
#define TIMER_CHANNEL_NUMOF         (4U)

/** @brief The driver handles short relative timeouts in hardware. */
#define PERIPH_TIMER_PROVIDES_SET

/** @brief Timer configuration for free-running counter and compare mode. */
typedef struct {
    TIM_TypeDef *dev;       /**< Timer registers */
    uint32_t rcc_mask;      /**< APB clock enable and reset bit */
    bus_t bus;              /**< Peripheral clock bus */
    uint8_t irqn;           /**< PFIC interrupt for capture/compare events */
} timer_conf_t;

/** @brief UART configuration. Both pins must match the selected AFIO mapping. */
typedef struct {
    USART_TypeDef *dev;     /**< USART/UART registers */
    GPIO_TypeDef *tx_port;  /**< TX GPIO port */
    GPIO_TypeDef *rx_port;  /**< RX GPIO port */
    uint32_t rcc_mask;      /**< Peripheral clock enable mask */
    bus_t bus;              /**< Peripheral clock bus */
    uint8_t irqn;           /**< PFIC interrupt number */
    uint8_t tx_pin;         /**< TX pin number within the port */
    uint8_t rx_pin;         /**< RX pin number within the port */
    uint8_t remap;          /**< Unshifted AFIO mapping number (0 = default) */
} uart_conf_t;

/** @brief Configure the system and bus clocks before peripheral initialization. */
void ch32v2x_v3x_clock_init(void);

/** @brief Enable the peripheral clocks selected by the RCC register mask. */
void periph_clk_en(bus_t bus, uint32_t mask);

/** @brief Disable the peripheral clocks selected by the RCC register mask. */
void periph_clk_dis(bus_t bus, uint32_t mask);

/** @brief Return the selected APB clock frequency in Hz. */
uint32_t periph_apb_clk(bus_t bus);

#ifdef __cplusplus
}
#endif
