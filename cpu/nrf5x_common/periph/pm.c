/*
 * SPDX-FileCopyrightText: 2017 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-FileCopyrightText: 2014-2017 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf5x_common
 * @ingroup     drivers_periph_pm
 * @{
 *
 * @file
 * @brief       NRF5x specific power management implementations
 *
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 * @author      Hauke Petersen <hauke.petersen@fu-berlin.de>
 *
 * @}
 */

#include "compiler_hints.h"
#include "cpu.h"
#include "irq.h"

#if defined(CPU_FAM_NRF53) || defined(CPU_FAM_NRF9160)
#  if defined(NRF_TRUSTZONE_NONSECURE) || defined(CPU_MODEL_NRF5340_NET)
#    define NRF_POWER NRF_POWER_NS
#  else
#    define NRF_POWER NRF_POWER_S
#  endif
#endif

/* Workaround inconsistency between nRF9160 / nRF53 headers */
#ifdef REGULATORS_SYSTEMOFF_SYSTEMOFF_Enable
#define REGULATORS_SYSTEMOFF_SYSTEMOFF_Enter REGULATORS_SYSTEMOFF_SYSTEMOFF_Enable
#endif

/* The nRF54L headers provide no enumerator value for the SYSTEMOFF field,
 * only the (single bit) mask */
#if !defined(REGULATORS_SYSTEMOFF_SYSTEMOFF_Enter) && \
    defined(REGULATORS_SYSTEMOFF_SYSTEMOFF_Msk)
#  define REGULATORS_SYSTEMOFF_SYSTEMOFF_Enter REGULATORS_SYSTEMOFF_SYSTEMOFF_Msk
#endif

void pm_off(void)
{
#if defined(CPU_MODEL_NRF5340_NET)
    /* only the application core can turn the system off */
    irq_disable();
#elif defined(REGULATORS_SYSTEMOFF_SYSTEMOFF_Enter)
    NRF_REGULATORS_S->SYSTEMOFF = REGULATORS_SYSTEMOFF_SYSTEMOFF_Enter;
#else
#  if defined(CPU_FAM_NRF51)
    NRF_POWER->RAMON = 0;
#  else
    for (unsigned int i = 0; i < ARRAY_SIZE(NRF_POWER->RAM); i++) {
        NRF_POWER->RAM[i].POWERCLR = (POWER_RAM_POWERCLR_S1RETENTION_Msk |
                                      POWER_RAM_POWERCLR_S0RETENTION_Msk);
    }
#  endif
    NRF_POWER->SYSTEMOFF = POWER_SYSTEMOFF_SYSTEMOFF_Enter;
#endif
    /* make sure the write is done before going on: in debug interface mode,
     * System OFF is only emulated and the CPU keeps running */
    __DSB();
    loop_forever();
}
