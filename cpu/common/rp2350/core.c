/*
 * SPDX-FileCopyrightText: 2025 Tom Hert <git@annsann.eu>
 * SPDX-FileCopyrightText: 2025 HAW Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#include "compat_layer.h"
#include "container.h"
#include "periph_cpu.h"
#include "multicore.h"

/**
 * The stack used by core 1 for @ref core1_init
 * @note Size is defined by THREAD_STACKSIZE_SECOND_CORE
 */
static uint32_t core_1_stack[THREAD_STACKSIZE_SECOND_CORE / sizeof(uint32_t)]
    __attribute__((aligned(8)));

/** Function and argument for @ref _core1_trampoline */
static core_1_fn_t _core_1_fn;
static void *_core_1_arg;

void core1_reset(void) {
    /* We force core1 off via the PSM, this also puts it into reset */
    atomic_set(&PSM->FRCE_OFF, 1<<core1_psm_bit);
}

void _core1_trampoline(void) {
    rp_arch_init();
    _core_1_fn(_core_1_arg);
}

static void _fifo_drain(void)
{
    while (SIO->FIFO_ST & 1<<SIO_FIFO_READ_VALID_BIT) {
        (void) SIO->FIFO_RD; /* Table 39 FIFO_RD */
    }
}

void core1_launch(void (*entry)(void), void *stack_top) {
    /* Reset core 1 (see 7.4.4). Reading FRCE_OFF back confirms that it is in
     * reset. Once released, it runs the boot ROM, which drains its FIFO and
     * then waits for the launch sequence (see 5.3) */
    atomic_set(&PSM->FRCE_OFF, 1<<core1_psm_bit);
    while (!(PSM->FRCE_OFF & 1<<core1_psm_bit)) {}
    _fifo_drain();
    atomic_clear(&PSM->FRCE_OFF, 1<<core1_psm_bit);

    /* Core 1 drains its FIFO and pushes a zero once done. Values pushed
     * before would be lost, so wait for it. */
    while (!(SIO->FIFO_ST & 1<<SIO_FIFO_READ_VALID_BIT)) {}
    (void) SIO->FIFO_RD;

    /* The boot ROM expects two zeros (to synchronize, as it may still push
     * values of a previous run), a one, the vector table, the stack pointer
     * and the entry point. Every value is echoed, on any mismatch the
     * sequence starts over. */
    const uint32_t cmd_sequence[] = {
        0,
        0,
        1,
        (uint32_t) rp_get_vector_poiner(),
        (uint32_t) stack_top,
        (uint32_t) entry,
    };

    unsigned seq = 0;
    while (seq < ARRAY_SIZE(cmd_sequence)) {
        uint32_t cmd = cmd_sequence[seq];
        if (cmd == 0) {
            /* discard stale values and wake core 1 in case it waits for space
             * in its FIFO */
            _fifo_drain();
            rp_unblock_core();
        }

        /* Wait for space, then push the value and wake core 1 */
        while (!(SIO->FIFO_ST & 1<<SIO_FIFO_SEND_READY_BIT)) {}
        SIO->FIFO_WR = cmd;
        rp_unblock_core();

        /* Busy wait for the echo: core 0 may run with its interrupts
         * disabled here, so WFI would not wake up on the response */
        while (!(SIO->FIFO_ST & 1<<SIO_FIFO_READ_VALID_BIT)) {}
        uint32_t response = SIO->FIFO_RD;

        /* move to next state on correct response (echo-d value) otherwise start over */
        seq = (cmd == response) ? seq + 1 : 0;
    }
}

void core1_init(core_1_fn_t function, void *arg) {
    _core_1_fn = function;
    _core_1_arg = arg;
    /* the stack grows downwards: start at its end */
    core1_launch(_core1_trampoline, &core_1_stack[ARRAY_SIZE(core_1_stack)]);
}
