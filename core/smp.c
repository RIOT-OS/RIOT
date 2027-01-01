/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     core_smp
 * @{
 *
 * @file
 * @brief       Big kernel lock: irq_disable() and friends on multi-core systems
 *
 * On a single core, disabling interrupts guarantees exclusive access to all
 * kernel data. Code all over RIOT relies on that. To keep it correct on
 * multiple cores, @ref irq_disable additionally acquires a global lock, the
 * big kernel lock (BKL). It is recursive per core: once a core holds it,
 * further calls to @ref irq_disable on that core only nest.
 *
 * The lock is owned by the core rather than by a thread: a context switch
 * (which happens with the lock held) hands it over to the next thread on the
 * same core.
 *
 * The value returned by @ref irq_disable / @ref irq_enable encodes the
 * interrupt state of the core and what to do with the lock on
 * @ref irq_restore.
 *
 * @author      crasbe
 * @}
 */

#include <stdint.h>

#include "irq.h"
#include "smp.h"

/** The lock was acquired by this call, release it on restore */
#define BKL_TAKEN       (1U << 0)
/** The lock was released by this call, acquire it again on restore */
#define BKL_REACQUIRE   (1U << 1)
/** Bits used for the lock state in the returned value */
#define BKL_SHIFT       (2)

static smp_raw_spin_t _bkl;
/** Core holding the lock, -1 if none */
static volatile int8_t _bkl_owner = -1;

static inline bool _owned_by(unsigned core)
{
    return _bkl_owner == (int8_t)core;
}

static inline void _acquire(unsigned core)
{
    smp_raw_spin_lock(&_bkl);
    _bkl_owner = core;
}

static inline void _release(void)
{
    _bkl_owner = -1;
    smp_raw_spin_unlock(&_bkl);
}

unsigned irq_disable(void)
{
    unsigned state = irq_local_disable();
    unsigned core = smp_arch_core_id();

    if (_owned_by(core)) {
        return state << BKL_SHIFT;
    }

    _acquire(core);
    return (state << BKL_SHIFT) | BKL_TAKEN;
}

unsigned irq_enable(void)
{
    unsigned state = irq_local_disable();
    unsigned flags = 0;

    if (_owned_by(smp_arch_core_id())) {
        _release();
        flags = BKL_REACQUIRE;
    }

    irq_local_enable();
    return (state << BKL_SHIFT) | flags;
}

void irq_restore(unsigned state)
{
    if (state & BKL_REACQUIRE) {
        irq_local_disable();
        _acquire(smp_arch_core_id());
    }
    else if (state & BKL_TAKEN) {
        _release();
    }

    irq_local_restore(state >> BKL_SHIFT);
}

bool irq_is_enabled(void)
{
    return irq_local_is_enabled();
}

bool smp_bkl_acquire(void)
{
    unsigned core = smp_arch_core_id();

    if (_owned_by(core)) {
        return false;
    }

    _acquire(core);
    return true;
}

void smp_bkl_release(bool taken)
{
    if (taken) {
        _release();
    }
}

bool smp_bkl_is_held(void)
{
    return _owned_by(smp_arch_core_id());
}
