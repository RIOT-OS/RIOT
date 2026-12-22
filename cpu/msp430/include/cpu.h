/*
 * SPDX-FileCopyrightText: 2014 Freie Universität Berlin (FUB) & INRIA
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_msp430
 * @brief       Texas Instruments MSP430 specific code
 *
 * @{
 * @file
 * @brief       Texas Instruments MSP430 specific code
 *
 */

#include <stdint.h>

#include <msp430.h>

#include "sched.h"
#include "thread.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Wordsize in bit for MSP430 platforms
 */
#define WORDSIZE 16

/**
 * @brief   MSP430 has power management support
 */
#define PROVIDES_PM_SET_LOWEST

/**
 * @brief   Common entry and exit code of all interrupt service routines
 *
 * @warning Do not call this function directly, use @ref MSP430_ISR instead.
 *
 * This expects `r15` to be pushed on the stack and to contain the address of
 * the handler to call. It saves the context of the interrupted thread, runs
 * the handler on the ISR stack, invokes the scheduler if requested, and
 * restores the context of the (possibly different) thread to resume. If no
 * thread was started yet, the handler runs on the boot stack instead.
 */
void __attribute__((naked)) _msp430_isr_common(void);

/**
 * @brief   Initialize the ISR stack
 * @internal
 *
 * This fills the ISR stack with canaries to allow measuring its usage. It
 * must be called during boot before interrupts are enabled.
 */
void msp430_isr_stack_init(void);

/**
 * @brief   Define an interrupt service routine
 *
 * @param[in]   vector      Interrupt vector number, e.g. `TIMER0_A0_VECTOR`
 * @param[in]   handler     Name of the handler function to define
 *
 * Usage:
 *
 * ```c
 * MSP430_ISR(TIMER0_A0_VECTOR, isr_timer0_a0)
 * {
 *     do_something();
 * }
 * ```
 *
 * The handler is a regular C function with a regular stack frame that runs
 * on the ISR stack.
 *
 * The macro also defines a tiny stub named `<handler>_stub` and places it in
 * the interrupt vector table. The stub only passes the address of the handler
 * to @ref _msp430_isr_common, which contains the entry and exit code shared by
 * all interrupt service routines.
 */
#define MSP430_ISR(vector, handler)                                     \
    static void handler(void);                                          \
    void __attribute__((naked, interrupt(vector))) handler ## _stub(void) \
    {                                                                   \
        __asm__ volatile(                                               \
            "push r15"          "\n\t"                                  \
            "mov %[func], r15"  "\n\t"                                  \
            "br %[common]"      "\n\t"                                  \
            : /* no outputs */                                          \
            : [func]    "i"(handler),                                   \
              [common]  "i"(_msp430_isr_common)                         \
        );                                                              \
    }                                                                   \
    static void handler(void)

/**
 * @brief   The current ISR state (inside or not)
 */
extern volatile int __irq_is_in;

/**
 * @brief   Returns the last instruction's address
 */
__attribute__((always_inline))
static inline uintptr_t cpu_get_caller_pc(void)
{
    return (uintptr_t)__builtin_return_address(0);
}

#ifdef __cplusplus
}
#endif

/** @} */
