/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         cpu_ch32v20x
 * @brief           CH32V20x CPU interface
 *
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "cpu_conf.h"
#include "cpu_common.h"

#include "ch32v20x.h"

/* The device header omits these APB1 enable masks. Use the same names as
 * CH32V30x board configurations, backed by the WCH RCC header. */
#define RCC_TIM4EN      RCC_APB1Periph_TIM4
#define RCC_USART3EN    RCC_APB1Periph_USART3
#define RCC_UART4EN     RCC_APB1Periph_UART4
#define RCC_I2C2EN      RCC_APB1Periph_I2C2
#define RCC_SPI2EN      RCC_APB1Periph_SPI2
#if defined(CH32V20x_D8) || defined(CH32V20x_D8W)
#define RCC_TIM5EN      RCC_APB1Periph_TIM5
#endif
