/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53
 * @{
 *
 * @file
 * @brief       nRF5340 network core interrupt vector definitions
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <stdint.h>

#include "cpu.h"
#include "vectors_cortexm.h"

/* define a local dummy handler as it needs to be in the same compilation unit
 * as the alias definition */
void dummy_handler(void) {
    dummy_handler_default();
}

/* nRF5340 network core specific interrupt vectors */
WEAK_DEFAULT void isr_clock_power(void);
WEAK_DEFAULT void isr_radio(void);
WEAK_DEFAULT void isr_rng(void);
WEAK_DEFAULT void isr_gpiote(void);
WEAK_DEFAULT void isr_wdt(void);
WEAK_DEFAULT void isr_timer0(void);
WEAK_DEFAULT void isr_ecb(void);
WEAK_DEFAULT void isr_aar_ccm(void);
WEAK_DEFAULT void isr_temp(void);
WEAK_DEFAULT void isr_rtc0(void);
WEAK_DEFAULT void isr_ipc(void);
WEAK_DEFAULT void isr_serial0(void);
WEAK_DEFAULT void isr_egu0(void);
WEAK_DEFAULT void isr_rtc1(void);
WEAK_DEFAULT void isr_timer1(void);
WEAK_DEFAULT void isr_timer2(void);
WEAK_DEFAULT void isr_swi0(void);
WEAK_DEFAULT void isr_swi1(void);
WEAK_DEFAULT void isr_swi2(void);
WEAK_DEFAULT void isr_swi3(void);

/* CPU specific interrupt vector table */
ISR_VECTOR(1) const isr_t vector_cpu[CPU_IRQ_NUMOF] = {
 [CLOCK_POWER_IRQn] = isr_clock_power,
 [RADIO_IRQn]       = isr_radio,
 [RNG_IRQn]         = isr_rng,
 [GPIOTE_IRQn]      = isr_gpiote,
 [WDT_IRQn]         = isr_wdt,
 [TIMER0_IRQn]      = isr_timer0,
 [ECB_IRQn]         = isr_ecb,
 [AAR_CCM_IRQn]     = isr_aar_ccm,
 [TEMP_IRQn]        = isr_temp,
 [RTC0_IRQn]        = isr_rtc0,
 [IPC_IRQn]         = isr_ipc,
 [SERIAL0_IRQn]     = isr_serial0,
 [EGU0_IRQn]        = isr_egu0,
 [RTC1_IRQn]        = isr_rtc1,
 [TIMER1_IRQn]      = isr_timer1,
 [TIMER2_IRQn]      = isr_timer2,
 [SWI0_IRQn]        = isr_swi0,
 [SWI1_IRQn]        = isr_swi1,
 [SWI2_IRQn]        = isr_swi2,
 [SWI3_IRQn]        = isr_swi3,
};
