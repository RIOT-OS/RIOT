/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_rpx0xx
 * @{
 *
 * @file
 * @brief       Multi-core support of the RP2040
 *
 * @author      crasbe
 * @}
 */

#include <assert.h>
#include <stdint.h>

#include "container.h"
#include "cpu.h"
#include "irq.h"
#include "smp.h"
#include "vectors_cortexm.h"

#include "hardware/regs/psm.h"
#include "hardware/regs/sio.h"

/** Main stack of core 1, used by its interrupt service routines */
static uint32_t _core1_isr_stack[ISR_STACKSIZE / sizeof(uint32_t)]
    __attribute__((aligned(8)));

/** Handlers of the CPU specific interrupts, defined in vectors.c */
extern const isr_t vector_cpu[CPU_IRQ_NUMOF];

/** Vector table, defined by the linker script */
extern uint32_t _isr_vectors;

/**
 * @brief   Calls the handler of the active interrupt holding the big kernel
 *          lock, see @ref core_smp
 *
 * Nested interrupts of the same core see the lock as held by their core and
 * pass. The lock state only changes with the interrupts of this core
 * disabled, so that no nested interrupt observes it half way.
 */
static void _isr_entry(void)
{
    unsigned irqn = (__get_IPSR() & 0x3f) - 16;

    unsigned state = irq_local_disable();
    bool taken = smp_bkl_acquire();
    irq_local_restore(state);

    vector_cpu[irqn]();

    state = irq_local_disable();
    smp_bkl_release(taken);
    irq_local_restore(state);
}

/* With core_smp, every CPU specific interrupt enters via _isr_entry */
#define E1  _isr_entry
#define E4  E1, E1, E1, E1
#define E16 E4, E4, E4, E4
static_assert(CPU_IRQ_NUMOF == 32, "update the vector table below");
ISR_VECTOR(1) const isr_t _smp_vector_cpu[CPU_IRQ_NUMOF] = {
    E16, E16,
};

static inline bool _fifo_valid(void)
{
    return SIO->FIFO_ST & SIO_FIFO_ST_VLD_BITS;
}

static void _fifo_drain(void)
{
    while (_fifo_valid()) {
        (void)SIO->FIFO_RD;
    }
}

/* Inter-processor interrupt, raised while the FIFO from the other core holds
 * data. Each core only sees its own SIO_IRQ_PROCx. */
static void _isr_ipi(void)
{
    _fifo_drain();
    /* clear sticky overflow / underflow flags, those raise the IRQ as well */
    SIO->FIFO_ST = SIO_FIFO_ST_ROE_BITS | SIO_FIFO_ST_WOF_BITS;
    /* the core that sent the IPI requested the context switch */
    cortexm_isr_end();
}

void isr_sio_proc0(void)
{
    _isr_ipi();
}

void isr_sio_proc1(void)
{
    _isr_ipi();
}

static void _core1_launch(void (*entry)(void), void *stack_top)
{
    /* Reset core 1. Once released, it runs the boot ROM, which drains its
     * FIFO, pushes a zero and waits for the launch sequence (see 2.8.2) */
    PSM->FRCE_OFF |= PSM_FRCE_OFF_PROC1_BITS;
    while (!(PSM->FRCE_OFF & PSM_FRCE_OFF_PROC1_BITS)) {}
    _fifo_drain();
    PSM->FRCE_OFF &= ~PSM_FRCE_OFF_PROC1_BITS;

    while (!_fifo_valid()) {}
    (void)SIO->FIFO_RD;

    const uint32_t cmd_sequence[] = {
        0, 0, 1,
        (uint32_t)&_isr_vectors,
        (uint32_t)stack_top,
        (uint32_t)entry,
    };

    unsigned seq = 0;
    while (seq < ARRAY_SIZE(cmd_sequence)) {
        uint32_t cmd = cmd_sequence[seq];
        if (cmd == 0) {
            _fifo_drain();
            __SEV();
        }
        while (!(SIO->FIFO_ST & SIO_FIFO_ST_RDY_BITS)) {}
        SIO->FIFO_WR = cmd;
        __SEV();

        /* busy wait: interrupts are disabled, WFI would not wake up */
        while (!_fifo_valid()) {}
        uint32_t response = SIO->FIFO_RD;
        seq = (cmd == response) ? seq + 1 : 0;
    }
}

static void _core1_entry(void)
{
    /* the NVIC and the system control block are per core */
    cortexm_init();
    _fifo_drain();
    SIO->FIFO_ST = SIO_FIFO_ST_ROE_BITS | SIO_FIFO_ST_WOF_BITS;
    NVIC_EnableIRQ(SIO_IRQ_PROC1_IRQn);

    kernel_init_secondary(1);
}

void smp_arch_core_start(unsigned core)
{
    assert(core == 1);
    (void)core;

    _core1_launch(_core1_entry, &_core1_isr_stack[ARRAY_SIZE(_core1_isr_stack)]);

    /* core 0 receives inter-processor interrupts from now on, the FIFO was
     * used for the launch sequence until here */
    _fifo_drain();
    SIO->FIFO_ST = SIO_FIFO_ST_ROE_BITS | SIO_FIFO_ST_WOF_BITS;
    NVIC_EnableIRQ(SIO_IRQ_PROC0_IRQn);
}

void smp_arch_core_notify(unsigned core)
{
    assert(core != smp_arch_core_id());
    (void)core;

    /* if the FIFO is full, the other core has IPIs pending anyway */
    if (SIO->FIFO_ST & SIO_FIFO_ST_RDY_BITS) {
        SIO->FIFO_WR = 0;
    }
}
