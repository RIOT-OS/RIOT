/*
 * SPDX-FileCopyrightText: 2020 Sören Tempel <tempel@uni-bremen.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup tests
 * @{
 *
 * @file
 * @brief Test application for the mpu_noexec_stack pseudo-module
 *
 * @author Sören Tempel <tempel@uni-bremen.de>
 *
 * @}
 */

#include <stdio.h>
#include <stdint.h>
#include <stdatomic.h>

#include "cpu.h"
#include "mpu.h"

/* RIOT's MPU headers gracefully fail when no MPU is present.
 * Use this to catch if RIOT's features are correctly gating MPU use.
 */
#if !__MPU_PRESENT
#error "(!__MPU_PRESENT)"
#endif

#define JMPBUF_SIZE 3

int main(void)
{
    uint32_t buf[JMPBUF_SIZE];

    /* The RAM must still allow the exclusive accesses of the atomics. Use the
     * middle of it, as it can start with the TCM of the Cortex-M7, where they
     * always work */
    atomic_uint *counter = (atomic_uint *)(CPU_RAM_BASE + CPU_RAM_SIZE / 2);
    atomic_init(counter, 0);
    atomic_fetch_add(counter, 1);
    printf("Atomic counter in RAM = %u\n", atomic_load(counter));

    /* Fill the buffer with invalid instructions */
    for (unsigned i = 0; i < JMPBUF_SIZE; i++) {
        buf[i] = UINT32_MAX;
    }

    puts("Attempting to jump to stack buffer ...\n");
    __asm__ volatile ("BX %0"
                      : /* no output operands */
                      : "r" ((uint8_t*)&buf + 1)); /* LSB must be set for thumb2 */

    return 0;
}
