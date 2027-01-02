/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         boards_weact-bluepill-ch32v203c8t6
 * @brief           Board definitions for the WeAct BluePill+ CH32V203C8T6
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "periph/gpio.h"

/**
 * @name    Blue user LED on PB2 (active high)
 * @{
 */
#define LED0_PIN        GPIO_PIN(2, 13)
#define LED0_ON         gpio_set(LED0_PIN)
#define LED0_OFF        gpio_clear(LED0_PIN)
#define LED0_TOGGLE     gpio_toggle(LED0_PIN)
/** @} */

/**
 * @name    User key on PA0 (active high)
 * @{
 */
#define BTN0_PIN        GPIO_PIN(0, 0)
#define BTN0_MODE       GPIO_IN_PD
/** @} */
