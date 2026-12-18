/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_nrf54l
 * @{
 *
 * @file
 * @brief       nRF54L specific CPU configuration
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

/* keep the include order: types must come first, the peripheral instances
 * (global) second and the core specific definitions (application) last */
#if defined(CPU_MODEL_NRF54L15XXAA)
#  include "nrf54l/nrf54l15/nrf54l15_types.h"
#  include "nrf54l/nrf54l15/nrf54l15_global.h"
#  include "nrf54l/nrf54l15/nrf54l15_application.h"
#  include "nrf54l/nrf54l15/nrf54l15_application_peripherals.h"
#elif defined(CPU_MODEL_NRF54LM20BXXAA)
#  include "nrf54l/nrf54lm20b/nrf54lm20b_types.h"
#  include "nrf54l/nrf54lm20b/nrf54lm20b_global.h"
#  include "nrf54l/nrf54lm20b/nrf54lm20b_application.h"
#  include "nrf54l/nrf54lm20b/nrf54lm20b_application_peripherals.h"
#else
#  error "The CPU_MODEL of your board is currently not supported"
#endif

#include "cpu_conf_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    ARM Cortex-M specific CPU configuration
 * @{
 */
#define CPU_DEFAULT_IRQ_PRIO            (1U)          /**< Default ARM IRQ priority */
#define CPU_FLASH_BASE                  (0x00000000)  /**< RRAM base address */
#ifdef CPU_MODEL_NRF54LM20BXXAA
#  define CPU_IRQ_NUMOF                 (290U)        /**< nRF54LM20B specific IRQ count */
#else
#  define CPU_IRQ_NUMOF                 (270U)        /**< nRF54L specific IRQ count */
#endif
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
