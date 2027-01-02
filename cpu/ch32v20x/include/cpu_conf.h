/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         cpu_ch32v20x
 * @brief           CH32V20x core configuration
 *
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "cpu_conf_common.h"

/** @brief PFIC table size, including core vectors and reserved slots. */
#if defined(CH32V20x_D8) || defined(CH32V20x_D8W)
#define PFIC_NUM_INTERRUPTS     (70)    /* OSCWakeUp_IRQn = 69 */
#else
#define PFIC_NUM_INTERRUPTS     (63)    /* DMA1_Channel8_IRQn = 62 */
#endif
