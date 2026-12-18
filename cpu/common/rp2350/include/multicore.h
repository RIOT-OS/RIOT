/*
 * SPDX-FileCopyrightText: 2025 Tom Hert <git@annsann.eu>
 * SPDX-FileCopyrightText: 2025 HAW Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_rp2350
 * @{
 * @file
 * @brief           CPU configuration for the RP2350
 *
 * @author          Tom Hert <git@annsann.eu>
 */

#include "periph_cpu.h"
#include "thread_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Table 37 FIFO_ST, 1 if not empty*/
#define SIO_FIFO_READ_VALID_BIT 0
/** TABLE 37, 1 if not full */
#define SIO_FIFO_SEND_READY_BIT 1
/** PSM bit for core 1 */
#define core1_psm_bit 24

/**
 * @brief Stack size for core 1
 * @note If not defined, defaults to THREAD_STACKSIZE_MAIN
 */
#ifndef THREAD_STACKSIZE_SECOND_CORE
#  define THREAD_STACKSIZE_SECOND_CORE THREAD_STACKSIZE_MAIN
#endif

/**
 * The function signature used for any function passed onto
 * core 1
 */
typedef void *(*core_1_fn_t)(void *arg);

/**
 * @brief Reset Core 1, putting it back into the reset state
 */
void core1_reset(void);

/**
 * @brief   Reset core 1 and let it execute @p entry
 *
 * Core 1 starts in privileged thread mode, using the main stack pointer and
 * the vector table of core 0. It must initialize its core specific hardware
 * (e.g. NVIC) itself.
 *
 * @param[in]   entry       function to execute on core 1, must not return
 * @param[in]   stack_top   initial main stack pointer of core 1, the end of
 *                          its stack, aligned to 8 bytes
 */
void core1_launch(void (*entry)(void), void *stack_top);

/**
 * @brief Init Core 1
 * @param function The function to be loaded onto Core 1
 * @param arg The argument to pass onto the the function (NULL if none)
 */
void core1_init(core_1_fn_t function, void *arg);

/**
 * @brief This is the internal trampoline setting everything up
 *  before the entry function passed to @ref core1_init gets executed
 */
void _core1_trampoline(void);

#ifdef __cplusplus
}
#endif

/** @} */
