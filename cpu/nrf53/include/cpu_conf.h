/*
 * SPDX-FileCopyrightText: 2023 Mesotic SAS
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_nrf53
 * @{
 *
 * @file
 * @brief       nRF53 specific CPU configuration
 *
 * @author      Dylan Laduranty <dylan.laduranty@mesotic.com>
 *
 */

#ifdef CPU_MODEL_NRF5340_APP
#  include "vendor/nrf5340_application.h"
#  include "vendor/nrf5340_application_bitfields.h"
#  include "vendor/nrf5340_application_peripherals.h"
#elif defined(CPU_MODEL_NRF5340_NET)
#  include "vendor/nrf5340_network.h"
#  include "vendor/nrf5340_network_bitfields.h"
#  include "vendor/nrf5340_network_peripherals.h"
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
#define CPU_DEFAULT_IRQ_PRIO            (1U)    /**< Default ARM IRQ priority */

#ifdef CPU_MODEL_NRF5340_APP
#  define CPU_FLASH_BASE                (0x00000000) /**< ROM Base Address */
#  define CPU_IRQ_NUMOF                 (69U)   /**< nRF53 specific IRQ count */
#elif defined(CPU_MODEL_NRF5340_NET)
#  define CPU_FLASH_BASE                (0x01000000) /**< ROM Base Address */
#  define CPU_IRQ_NUMOF                 (30U)   /**< nRF53 specific IRQ count */
#endif
/** @} */

/**
 * @brief   Flash page configuration
 * @{
 */
#ifdef CPU_MODEL_NRF5340_NET
#  define FLASHPAGE_SIZE            (2048U)  /**< Size of a page in bytes */
#  define FLASHPAGE_NUMOF           (128U)   /**< Total number of flash pages */
#else
#  define FLASHPAGE_SIZE            (4096U)  /**< Size of a page in bytes */
#  define FLASHPAGE_NUMOF           (256U)   /**< Total number of flash pages */
#endif

/* The minimum block size which can be written is 4B. However, the erase
 * block is always FLASHPAGE_SIZE.
 */
#define FLASHPAGE_WRITE_BLOCK_SIZE      (4U)    /**< Minimum block size */
/* Writing should be always 4 bytes aligned */
#define FLASHPAGE_WRITE_BLOCK_ALIGNMENT (4U)    /**< Mandatory alignment */
/** @} */

/**
 * @brief   Pause the watchdog while a debugger halts the core
 *
 * The watchdog survives the debugger resets and the access port of the core
 * is closed until the firmware opens it after a reset: a watchdog reset while
 * the debugger holds the core halted locks the debugger out, it then erases
 * the flash of both cores to get access again.
 */
#define NRF_WDT_HALT_MODE               (WDT_CONFIG_HALT_Pause)

#ifdef __cplusplus
}
#endif

/** @} */
