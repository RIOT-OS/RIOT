/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         boards_yd-ch32v307vct6
 * @brief           Board definitions for the YD-CH32V307VCT6
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "periph/gpio.h"

/**
 * @name    Red LED1 on PA15 (active high)
 * @{
 */
#define LED0_PIN        GPIO_PIN(0, 15)
#define LED0_ON         gpio_set(LED0_PIN)
#define LED0_OFF        gpio_clear(LED0_PIN)
#define LED0_TOGGLE     gpio_toggle(LED0_PIN)
/** @} */

/**
 * @name    Green LED2 on PB4 (active high)
 * @{
 */
#define LED1_PIN        GPIO_PIN(1, 4)
#define LED1_ON         gpio_set(LED1_PIN)
#define LED1_OFF        gpio_clear(LED1_PIN)
#define LED1_TOGGLE     gpio_toggle(LED1_PIN)
/** @} */

/**
 * @name    USB button on PB3 (active low)
 * @{
 */
#define BTN0_PIN        GPIO_PIN(1, 3)
#define BTN0_MODE       GPIO_IN_PU
/** @} */
