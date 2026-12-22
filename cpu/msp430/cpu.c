/*
 * SPDX-FileCopyrightText: 2016 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-FileCopyrightText: 2014 Freie Universität Berlin (FUB) & INRIA
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#include <assert.h>
#include <stddef.h>

#include "cpu.h"
#include "irq.h"
#include "sched.h"
#include "thread.h"

/* The assembly below accesses thread_t::sp via the pointer to the thread */
static_assert(offsetof(thread_t, sp) == 0, "thread_t::sp must be first member");

/* the currently active thread, see thread_get_active() */
extern volatile thread_t *sched_active_thread;
/* .noinit: zeroing the ISR stack is pointless */
static char __attribute__((section(".noinit"), aligned(2)))
    isr_stack[ISR_STACKSIZE];

#ifdef __MSP430X__
#  define PUSH_R14_TO_R4    "pushm.w #11, r14"  "\n\t"
#  define POP_R4_TO_R15     "popm.w #12, r15"   "\n\t"
#else
#  define PUSH_R14_TO_R4    "push r14"          "\n\t" \
                            "push r13"          "\n\t" \
                            "push r12"          "\n\t" \
                            "push r11"          "\n\t" \
                            "push r10"          "\n\t" \
                            "push r9"           "\n\t" \
                            "push r8"           "\n\t" \
                            "push r7"           "\n\t" \
                            "push r6"           "\n\t" \
                            "push r5"           "\n\t" \
                            "push r4"           "\n\t"
#  define POP_R4_TO_R15     "pop r4"            "\n\t" \
                            "pop r5"            "\n\t" \
                            "pop r6"            "\n\t" \
                            "pop r7"            "\n\t" \
                            "pop r8"            "\n\t" \
                            "pop r9"            "\n\t" \
                            "pop r10"           "\n\t" \
                            "pop r11"           "\n\t" \
                            "pop r12"           "\n\t" \
                            "pop r13"           "\n\t" \
                            "pop r14"           "\n\t" \
                            "pop r15"           "\n\t"
#endif

/**
 * @brief   Restore the context of the active thread and resume it
 *
 * The stack of the thread must contain the PC and the SR (as pushed by the
 * hardware when an IRQ is entered), followed by the registers r15 to r4.
 */
static void __attribute__((naked, used)) msp430_context_restore(void)
{
    __asm__ volatile(
        "mov &%c[active], r12"                  "\n\t"
        "mov @r12, r1"                          "\n\t"
        ".global msp430_context_pop"            "\n\t"
        "msp430_context_pop:"                   "\n\t"
        POP_R4_TO_R15
        "reti"                                  "\n\t"
        : /* no outputs */
        : [active]          "i"(&sched_active_thread)
    );
}

void __attribute__((naked)) _msp430_isr_common(void)
{
    /* Stack layout at this point:
     *
     *  4(r1): PC of the interrupted thread (pushed by the hardware)
     *  2(r1): SR of the interrupted thread (pushed by the hardware)
     *  0(r1): r15 of the interrupted thread (pushed by the ISR stub)
     *
     * r15 contains the address of the handler.
     */
    __asm__ volatile(
        /* modify the SR pushed to the stack to not go to power saving mode
         * right again when returning */
        "bic %[lpm_bits], 2(r1)"                "\n\t"
        /* save the remaining registers of the interrupted thread */
        PUSH_R14_TO_R4
        /* store the stack pointer in the thread_t of the active thread,
         * unless the IRQ hit during boot before any thread was started.
         * r10 is callee-saved, so it survives the call of the handler */
        "mov &%c[active], r10"                  "\n\t"
        "tst r10"                               "\n\t"
        "jz 2f"                                 "\n\t"
        "mov r1, 0(r10)"                        "\n\t"
        /* switch to the ISR stack and run the handler */
        "mov %[isr_stack], r1"                  "\n\t"
        "2:"                                    "\n\t"
        "mov #1, &%c[irq_is_in]"                "\n\t"
        "call r15"                              "\n\t"
        "clr &%c[irq_is_in]"                    "\n\t"
        /* during boot: return to the interrupted code on the boot stack */
        "tst r10"                               "\n\t"
        "jz msp430_context_pop"                 "\n\t"
        /* run the scheduler, if requested */
        "tst &%c[switch_request]"               "\n\t"
        "jz 1f"                                 "\n\t"
        "call %[sched_run]"                     "\n\t"
        "1:"                                    "\n\t"
        "br %[restore]"                         "\n\t"
        : /* no outputs */
        : [lpm_bits]        "i"(CPUOFF | SCG0 | SCG1 | OSCOFF),
          [active]          "i"(&sched_active_thread),
          [isr_stack]       "i"(&isr_stack[ISR_STACKSIZE]),
          [irq_is_in]       "i"(&__irq_is_in),
          [switch_request]  "i"(&sched_context_switch_request),
          [sched_run]       "i"(sched_run),
          [restore]         "i"(msp430_context_restore)
    );
}

/**
 * @brief   Save the context of the calling thread, run the scheduler, and
 *          resume the thread to run next
 *
 * The caller uses CALL, which pushes the return address on the stack. By
 * pushing the SR right after it, the stack looks exactly as if the thread
 * had been interrupted by an IRQ. Hence, msp430_context_restore() can resume
 * the thread using reti, which continues right after the CALL.
 */
static void __attribute__((naked, noinline)) _yield(void)
{
    __asm__ volatile(
        /* save SR, reti will restore it and thus the IRQ state */
        "push r2"                               "\n\t"
        "dint"                                  "\n\t"
        /* dint takes an additional CPU cycle to take effect */
        "nop"                                   "\n\t"
        "push r15"                              "\n\t"
        PUSH_R14_TO_R4
        /* store the stack pointer in the thread_t of the active thread */
        "mov &%c[active], r14"                  "\n\t"
        "mov r1, 0(r14)"                        "\n\t"
        "call %[sched_run]"                     "\n\t"
        "br %[restore]"                         "\n\t"
        : /* no outputs */
        : [active]          "i"(&sched_active_thread),
          [sched_run]       "i"(sched_run),
          [restore]         "i"(msp430_context_restore)
    );
}

void thread_yield_higher(void)
{
    if (irq_is_in()) {
        /* _msp430_isr_common() will run the scheduler when the ISR is done */
        sched_context_switch_request = 1;
        return;
    }

    _yield();
}

void msp430_isr_stack_init(void)
{
    /* fill the ISR stack with canaries as expected by
     * measure_stack_free_internal() */
    for (uintptr_t *pos = (uintptr_t *)(uintptr_t)isr_stack;
         pos < (uintptr_t *)(uintptr_t)&isr_stack[ISR_STACKSIZE];
         pos++) {
        *pos = (uintptr_t)pos;
    }
}

int thread_isr_stack_usage(void)
{
    return ISR_STACKSIZE - measure_stack_free_internal(isr_stack,
                                                       ISR_STACKSIZE);
}

void *thread_isr_stack_pointer(void)
{
    if (!irq_is_in()) {
        /* the ISR stack is empty when not in ISR context */
        return &isr_stack[ISR_STACKSIZE];
    }

    void *sp;
    __asm__ volatile("mov r1, %[sp]" : [sp] "=r"(sp));
    return sp;
}

void *thread_isr_stack_start(void)
{
    return isr_stack;
}

NORETURN void cpu_switch_context_exit(void)
{
    sched_run();

    __asm__ volatile(
        "br %[restore]"                         "\n\t"
        : /* no outputs */
        : [restore]         "i"(msp430_context_restore)
    );

    UNREACHABLE();
}

/**
 * mspgcc handles main specially - it does not return but falls
 * through to section .fini9.
 * To "fix" this, we put a return in section .fini9 to make main
 * behave like a regular function. This enables a common
 * thread_stack_init behavior. */
__attribute__((section (".fini9"))) void __main_epilogue(void) { __asm__("ret"); }

/* ------------------------------------------------------------------------- */
/*  Processor specific routine - here for MSP */
/* ------------------------------------------------------------------------- */
char *thread_stack_init(thread_task_func_t task_func, void *arg, void *stack_start, int stack_size)
{
    unsigned short stk = (unsigned short)((uintptr_t) stack_start + stack_size);

    /* ensure correct stack alignment (on 16-bit boundary) */
    stk &= 0xfffe;
    unsigned short *stackptr = (unsigned short *)stk;

    /* now make SP point on the first AVAILABLE slot in stack */
    --stackptr;

    *stackptr = (unsigned short) sched_task_exit;
    --stackptr;

    *stackptr = (unsigned short) task_func;
    --stackptr;

    /* initial value for SR */
    *stackptr = GIE;
    --stackptr;

    /* Space for registers. */
    for (unsigned int i = 15; i > 4; i--) {
        *stackptr = i;
        --stackptr;
    }

    /* set arg to R12
       this was R15 in mspgcc, see https://www.ti.com/lit/an/slaa664/slaa664.pdf
       stackptr points to R3, so write arg 9 words after that.
    */
    stackptr[8] = (intptr_t)arg;

    return (char *) stackptr;
}
