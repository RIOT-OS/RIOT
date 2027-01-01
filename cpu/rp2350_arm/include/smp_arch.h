/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @addtogroup  cpu_rp2350_arm
 * @{
 *
 * @file
 * @brief       Multi-core support of the RP2350 (Arm Cortex-M33)
 *
 * Core 1 is started via the boot ROM launch protocol. Inter-processor
 * interrupts use doorbell 0 of the SIO (`SIO_IRQ_BELL`). Spin locks use the
 * exclusive access instructions rather than the SIO hardware spin locks,
 * which are affected by erratum RP2350-E2.
 *
 * Each core has its own NVIC: a peripheral interrupt is delivered to the
 * core(s) it was enabled on. Drivers are initialized on core 0, so their
 * interrupts are handled there.
 *
 * @author      crasbe
 */

#include "cpu_conf.h"

#ifdef __cplusplus
extern "C" {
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

void smp_arch_core_start(unsigned core);

void smp_arch_core_notify(unsigned core);
#endif /* DOXYGEN */

#ifdef __cplusplus
}
#endif

/** @} */
