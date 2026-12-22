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
 * @brief       Basic definitions for the TI MSP-EXP430FR5994 LaunchPad
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include "cpu.h"
#include "periph_cpu.h"
#include "periph/gpio_ll.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    ztimer configuration
 * @{
 */
#define CONFIG_ZTIMER_USEC_WIDTH        16      /**< running on a 16-bit timer */
/** @} */

/**
 * @name    LED pin definitions and handlers
 *
 * The LEDs are initialized by the `periph_init_leds` module.
 * @{
 */
#define LED0_PIN                GPIO_PIN(P1, 0) /**< LED1 (red) */
#define LED1_PIN                GPIO_PIN(P1, 1) /**< LED2 (green) */

#define LED_PORT                GPIO_PORT_1     /**< GPIO port of the LEDs */
#define LED0_MASK               BIT0            /**< bitmask of LED0 */
#define LED1_MASK               BIT1            /**< bitmask of LED1 */

#define LED0_ON                 gpio_ll_set(LED_PORT, LED0_MASK)    /**< Turn LED0 on */
#define LED0_OFF                gpio_ll_clear(LED_PORT, LED0_MASK)  /**< Turn LED0 off */
#define LED0_TOGGLE             gpio_ll_toggle(LED_PORT, LED0_MASK) /**< Toggle LED0 */

#define LED1_ON                 gpio_ll_set(LED_PORT, LED1_MASK)    /**< Turn LED1 on */
#define LED1_OFF                gpio_ll_clear(LED_PORT, LED1_MASK)  /**< Turn LED1 off */
#define LED1_TOGGLE             gpio_ll_toggle(LED_PORT, LED1_MASK) /**< Toggle LED1 */
/** @} */

/**
 * @name    User button configuration
 * @{
 */
#define BTN0_PIN                GPIO_PIN(P5, 6) /**< Button S1 */
#define BTN0_MODE               GPIO_IN_PU      /**< Button S1 needs a pull up */
#define BTN1_PIN                GPIO_PIN(P5, 5) /**< Button S2 */
#define BTN1_MODE               GPIO_IN_PU      /**< Button S2 needs a pull up */
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
