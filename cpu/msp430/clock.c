/*
 * SPDX-FileCopyrightText: 2014 INRIA
 * SPDX-FileCopyrightText: 2023 Otto-von-Guericke-Universität Magdeburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430
 * @{
 * @file
 * @brief       MSP430 clock domain reference counting and low power mode
 *              selection common to all MSP430 families
 *
 * @author      Oliver Hahm <oliver.hahm@inria.fr>
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 * @author      Marian Buschsieweke <marian.buschsieweke@ovgu.de>
 *
 * @}
 */

#include <assert.h>
#include <stdint.h>

#include "atomic_utils.h"
#include "compiler_hints.h"
#include "periph_cpu.h"

static uint8_t msp430_clock_refcounts[MSP430_CLOCK_NUMOF];

void msp430_clock_acquire(msp430_clock_t clock)
{
    assume((unsigned)clock < MSP430_CLOCK_NUMOF);
    uint8_t before = atomic_fetch_add_u8(&msp430_clock_refcounts[clock], 1);
    (void)before;
    assert(before < UINT8_MAX);
}

void msp430_clock_release(msp430_clock_t clock)
{
    assume((unsigned)clock < MSP430_CLOCK_NUMOF);
    uint8_t before = atomic_fetch_sub_u8(&msp430_clock_refcounts[clock], 1);
    (void)before;
    assert(before > 0);
}

void pm_set_lowest(void)
{
    /* disable IRQs, wait two cycles for this to take effect, backup
     * state register */
    uint16_t state;
    __asm__ volatile(
        "bic %[gie], SR"                    "\n\t"
        "nop"                               "\n\t"
        "nop"                               "\n\t"
        "mov.w SR, %[state]"                "\n\t"
        : [state]   "=r"(state)
        : [gie]     "i"(GIE)
        : "memory"
    );

    /* When applying the power safe mode, we want to be able to wake up again.
     * So set global interrupt enable then. */
    state |= GIE;
    /* disabling CPU works always, even when keeping the clocks running */
    state |= CPUOFF | SCG0;

    if (msp430_clock_refcounts[MSP430_CLOCK_SUBMAIN] == 0) {
        state |= SCG1;
    }

    if (msp430_clock_refcounts[MSP430_CLOCK_AUXILIARY] == 0) {
        state |= OSCOFF;
    }

    /* Write new state. This should not need NOPs before and after, but the
     * assembler warning about possibly disabled IRQs cannot be disabled, so
     * let's waste two instructions for less noise. */
    __asm__ volatile(
        "nop"                               "\n\t"
        "mov.w %[state], SR"                "\n\t"
        "nop"                               "\n\t"
        : /* no outputs */
        : [state]   "r"(state)
        : "memory"
    );
}
