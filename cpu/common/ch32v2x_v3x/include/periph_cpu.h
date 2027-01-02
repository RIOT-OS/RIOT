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

/**
 * @name    Use RIOT's common I2C register access helpers
 * @{
 */
#define PERIPH_I2C_NEED_READ_REG
#define PERIPH_I2C_NEED_READ_REGS
#define PERIPH_I2C_NEED_WRITE_REG
#define PERIPH_I2C_NEED_WRITE_REGS
/** @} */

/** @brief I2C bus speed in Hz. */
#define HAVE_I2C_SPEED_T
typedef enum {
    I2C_SPEED_LOW    = KHZ(10),     /**< Low speed */
    I2C_SPEED_NORMAL = KHZ(100),    /**< Standard mode */
    I2C_SPEED_FAST   = KHZ(400),    /**< Fast mode */
} i2c_speed_t;

/** @brief I2C configuration. Both controllers use APB1 and GPIOB. */
typedef struct {
    I2C_TypeDef *dev;       /**< I2C1 or I2C2 */
    i2c_speed_t speed;      /**< SCL frequency */
    uint8_t remap;          /**< I2C1: 0 = PB6/PB7, 1 = PB8/PB9; I2C2: 0 = PB10/PB11 */
} i2c_conf_t;

/**
 * @name    Use RIOT's common SPI transfer helpers
 * @{
 */
#define PERIPH_SPI_NEEDS_TRANSFER_BYTE
#define PERIPH_SPI_NEEDS_TRANSFER_REG
#define PERIPH_SPI_NEEDS_TRANSFER_REGS
/** @} */

/** @brief SPI configuration. The AFIO mapping selects all three bus pins. */
typedef struct {
    SPI_TypeDef *dev;       /**< SPI registers */
    uint32_t rcc_mask;      /**< APB clock enable and reset bit */
    bus_t bus;              /**< Peripheral clock bus */
    uint8_t remap;          /**< 0 = default pins, 1 = alternate SPI1 or SPI3 pins */
} spi_conf_t;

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
