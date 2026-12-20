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
 * restores the context of the (possibly different) thread to resume.
 */
void __attribute__((naked)) msp430_isr_common(void);

/**
 * @brief   Define an interrupt service routine
 *
 * @param   vector      Interrupt vector number, e.g. `TIMER0_A0_VECTOR`
 * @param   handler     Name of the handler function to define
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
 * to @ref msp430_isr_common, which contains the entry and exit code shared by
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
              [common]  "i"(msp430_isr_common)                          \
        );                                                              \
    }                                                                   \
    static void handler(void)

/**
 * @brief   The current ISR state (inside or not)
 */
extern volatile int __irq_is_in;

/**
 * @brief   Save the current thread context from inside an ISR
 */
static inline void __attribute__((always_inline)) __save_context(void)
{
    __asm__("push r15");
    __asm__("push r14");
    __asm__("push r13");
    __asm__("push r12");
    __asm__("push r11");
    __asm__("push r10");
    __asm__("push r9");
    __asm__("push r8");
    __asm__("push r7");
    __asm__("push r6");
    __asm__("push r5");
    __asm__("push r4");

    __asm__("mov.w r1,%0" : "=r"(thread_get_active()->sp));
}

/**
 * @brief   Restore the thread context from inside an ISR
 */
static inline void __attribute__((always_inline)) __restore_context(void)
{
    __asm__("mov.w %0,r1" : : "m"(thread_get_active()->sp));

    __asm__("pop r4");
    __asm__("pop r5");
    __asm__("pop r6");
    __asm__("pop r7");
    __asm__("pop r8");
    __asm__("pop r9");
    __asm__("pop r10");
    __asm__("pop r11");
    __asm__("pop r12");
    __asm__("pop r13");
    __asm__("pop r14");
    __asm__("pop r15");
    __asm__("reti");
}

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
