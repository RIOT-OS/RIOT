/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_rp2350_arm
 * @{
 *
 * @file
 * @brief       Multi-core support of the RP2350 (Arm Cortex-M33)
 *
 * @author      crasbe
 * @}
 */

#include <assert.h>
#include <stdint.h>

#include "container.h"
#include "cpu.h"
#include "irq.h"
#include "multicore.h"
#include "smp.h"
#include "vectors_cortexm.h"

/** Doorbell used as inter-processor interrupt */
#define IPI_DOORBELL    (1U << 0)

/** Main stack of core 1, used by its interrupt service routines */
static uint32_t _core1_isr_stack[ISR_STACKSIZE / sizeof(uint32_t)]
    __attribute__((aligned(8)));

/** Handlers of the CPU specific interrupts, defined in vectors.c */
extern const void *vector_cpu[CPU_IRQ_NUMOF];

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
    unsigned irqn = (__get_IPSR() & 0x1ff) - 16;

    unsigned state = irq_local_disable();
    bool taken = smp_bkl_acquire();
    irq_local_restore(state);

    ((void (*)(void))vector_cpu[irqn])();

    state = irq_local_disable();
    smp_bkl_release(taken);
    irq_local_restore(state);
}

/* With core_smp, every CPU specific interrupt enters via _isr_entry */
#define E1  (void *)_isr_entry
#define E4  E1, E1, E1, E1
#define E16 E4, E4, E4, E4
static_assert(CPU_IRQ_NUMOF == 52, "update the vector table below");
ISR_VECTOR(1) const void *_smp_vector_cpu[CPU_IRQ_NUMOF] = {
    E16, E16, E16, E4,
};

void isr_sio_bell(void)
{
    SIO->DOORBELL_IN_CLR = IPI_DOORBELL;
    /* the core that rang the doorbell requested the context switch */
    cortexm_isr_end();
}

static void _core1_entry(void)
{
#ifdef __ARM_ARCH_8M_MAIN__
    __set_MSPLIM((uint32_t)&_core1_isr_stack[0]);
#endif
    /* the NVIC and the system control block are per core */
    cortexm_init_fpu();
    cortexm_init();
    NVIC_EnableIRQ(SIO_IRQ_BELL_IRQn);

    kernel_init_secondary(1);
}

void smp_arch_core_start(unsigned core)
{
    assert(core == 1);
    (void)core;

    /* core 0 receives inter-processor interrupts from now on */
    SIO->DOORBELL_IN_CLR = IPI_DOORBELL;
    NVIC_EnableIRQ(SIO_IRQ_BELL_IRQn);

    core1_launch(_core1_entry, &_core1_isr_stack[ARRAY_SIZE(_core1_isr_stack)]);
}

void smp_arch_core_notify(unsigned core)
{
    assert(core != smp_arch_core_id());
    (void)core;

    /* rings the doorbell of the opposite core */
    SIO->DOORBELL_OUT_SET = IPI_DOORBELL;
}
