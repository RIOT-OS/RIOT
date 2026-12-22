/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @addtogroup  cpu_rpx0xx
 * @{
 *
 * @file
 * @brief       Multi-core support of the RP2040
 *
 * Core 1 is started via the boot ROM launch protocol. Inter-processor
 * interrupts are sent through the inter-core FIFOs (`SIO_IRQ_PROC0/1`).
 * The Cortex-M0+ has no atomic read-modify-write instructions, so raw spin
 * locks are serialized by SIO hardware spin lock @ref RP2040_SMP_HW_SPINLOCK.
 *
 * Each core has its own NVIC: a peripheral interrupt is delivered to the
 * core(s) it was enabled on. Drivers are initialized on core 0, so their
 * interrupts are handled there.
 *
 * @author      crasbe
 */

#include <stdbool.h>

#include "cpu_conf.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   SIO hardware spin lock used to implement raw spin locks
 */
#ifndef RP2040_SMP_HW_SPINLOCK
#  define RP2040_SMP_HW_SPINLOCK    (31)
#endif

/* implementation of the architecture interface documented in smp.h */
#ifndef DOXYGEN
static inline unsigned smp_arch_core_id(void)
{
    return SIO->CPUID;
}

static inline void smp_arch_relax(void)
{
    __NOP();
}

#define HAVE_SMP_ARCH_RAW_SPIN
static inline bool smp_arch_raw_spin_trylock(unsigned char *locked)
{
    volatile uint32_t *hw = &SIO->SPINLOCK0 + RP2040_SMP_HW_SPINLOCK;

    /* reading a hardware spin lock returns nonzero if it has been acquired */
    while (!*hw) {}
    __DMB();
    bool success = !*(volatile unsigned char *)locked;
    /* only write when taking the lock: the unlock does not take the hardware
     * spin lock, so writing back 1 could undo an unlock in between */
    if (success) {
        *(volatile unsigned char *)locked = 1;
    }
    __DMB();
    *hw = 1;    /* release */

    return success;
}

static inline void smp_arch_raw_spin_unlock(unsigned char *locked)
{
    __DMB();
    *(volatile unsigned char *)locked = 0;
}

void smp_arch_core_start(unsigned core);

void smp_arch_core_notify(unsigned core);
#endif /* DOXYGEN */

#ifdef __cplusplus
}
#endif

/** @} */
