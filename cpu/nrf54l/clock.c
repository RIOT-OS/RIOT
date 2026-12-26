/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf54l
 * @{
 *
 * @file
 * @brief       Clock handling for the nRF54L family
 *
 * Only the HFXO request interface needed by the radio is implemented: the
 * CPU core and the basic peripherals run from the internal oscillators and
 * need no configuration, and the LFCLK is handled by the GRTC based RTT
 * driver.
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <assert.h>

#include "cpu.h"
#include "irq.h"
#include "nrf_clock.h"

static unsigned _hfxo_requests = 0;

void clock_hfxo_request(void)
{
    unsigned state = irq_disable();
    ++_hfxo_requests;
    if (_hfxo_requests == 1) {
        NRF_CLOCK->EVENTS_XOTUNED = 0;
        NRF_CLOCK->EVENTS_XOTUNEFAILED = 0;
        /* erratum 39: the device can behave erratically if the PLL is not
         * requested before the HFXO */
        NRF_CLOCK->TASKS_PLLSTART = 1;
        NRF_CLOCK->TASKS_XOSTART = 1;
    }
    irq_restore(state);

    /* the HFXO is only stable when it is tuned, which can take more than 1 ms:
     * the interrupts are enabled in the meantime */
    while (!NRF_CLOCK->EVENTS_XOTUNED && !NRF_CLOCK->EVENTS_XOTUNEFAILED) {}
}

void clock_hfxo_release(void)
{
    /* if this function is called while the counter is zero the state in a
     * driver requesting the HFXO is broken! */
    assert(_hfxo_requests);

    unsigned state = irq_disable();
    --_hfxo_requests;
    if (_hfxo_requests == 0) {
        NRF_CLOCK->TASKS_XOSTOP = 1;
        NRF_CLOCK->TASKS_PLLSTOP = 1;
    }
    irq_restore(state);
}
