/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    core_spin_lock  Spin Locks
 * @ingroup     core
 * @brief       Lightweight locks to protect data shared with interrupt
 *              service routines
 *
 * A spin lock protects a single object that is accessed from both thread
 * context and interrupt context. While a spin lock is held, interrupts are
 * disabled on the calling CPU core, so the critical section can neither be
 * interrupted by an ISR nor be preempted by another thread.
 *
 * Prefer a spin lock over a bare @ref irq_disable whenever only a specific
 * object needs protection: @ref irq_disable stops all interrupt processing
 * and, on multi-core systems, has to exclude all other cores from the kernel
 * as well. A spin lock only excludes code that takes the same lock.
 *
 * Without multi-core support, a spin lock compiles to exactly
 * @ref irq_disable and @ref irq_restore and occupies no memory, so there is
 * no penalty for using it.
 *
 * Usage:
 *
 * ```c
 * static struct {
 *     spin_lock_t lock;    // zero-initialized, i.e. unlocked
 *     unsigned count;
 * } _state;
 *
 * void _isr(void *arg)
 * {
 *     (void)arg;
 *     unsigned irq_state = spin_lock_irqsave(&_state.lock);
 *     _state.count++;
 *     spin_unlock_irqrestore(&_state.lock, irq_state);
 * }
 * ```
 *
 * ## Choosing a synchronization primitive
 *
 * | Shared between                  | Use                                       |
 * |:------------------------------- |:----------------------------------------- |
 * | threads only                    | @ref mutex_t                              |
 * | anyone, single integer/flag     | @ref sys_atomic_utils                     |
 * | threads and ISRs                | spin lock                                 |
 * | (legacy code only)              | @ref irq_disable / @ref irq_restore       |
 *
 * ## Rules
 *
 * - Keep critical sections short. Interrupts are disabled while the lock is
 *   held.
 * - Never block (e.g. @ref mutex_lock, @ref msg_receive, @ref ztimer_sleep)
 *   or yield while holding a spin lock.
 * - Spin locks are not recursive. Taking a lock that is already held by the
 *   caller deadlocks on multi-core systems.
 * - When holding multiple spin locks at once, always take them in the same
 *   order and release them in reverse order.
 * - Do not call @ref irq_disable or kernel functions using it (e.g.
 *   @ref mutex_unlock, @ref thread_flags_set, @ref msg_send) while holding a
 *   spin lock. Release the lock first. On multi-core systems, interrupt
 *   service routines run holding the big kernel lock (see @ref core_smp), so
 *   the opposite lock order deadlocks.
 * - Protect an object either consistently with a spin lock or consistently
 *   with @ref irq_disable. A spin lock does not exclude code that only
 *   disables interrupts on another CPU core.
 *
 * @{
 *
 * @file
 * @brief       Spin lock API
 *
 * @author      crasbe
 */

#include "irq.h"
#include "modules.h"
#include "smp.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   A spin lock
 *
 * A spin lock that is all zeros is unlocked, so a statically allocated or
 * otherwise zero-initialized spin lock needs no further initialization.
 * Use @ref spin_lock_init otherwise.
 *
 * @note    The contents are private.
 */
#if IS_USED(MODULE_CORE_SMP) && !DOXYGEN
typedef smp_raw_spin_t spin_lock_t;
#elif defined(__cplusplus) || IS_USED(MODULE_CPP) || DOXYGEN
/* An empty struct has size 0 in C but size 1 in C++, which would make C and
 * C++ code disagree on the layout of structures embedding a spin lock. Add a
 * dummy member if C++ is used anywhere in the application. */
typedef struct {
    char unused;    /**< prevents an empty struct, has no meaning */
} spin_lock_t;
#else
__extension__ typedef struct { } spin_lock_t;
#endif

/**
 * @brief   Initialize a spin lock
 *
 * @param[out]  lock    spin lock to initialize
 */
static inline void spin_lock_init(spin_lock_t *lock)
{
#if IS_USED(MODULE_CORE_SMP)
    smp_raw_spin_unlock(lock);
#else
    (void)lock;
#endif
}

/**
 * @brief   Disable interrupts on the calling CPU core and acquire a spin lock
 *
 * @param[in,out]   lock    spin lock to acquire
 *
 * @return  Interrupt state to pass to @ref spin_unlock_irqrestore
 */
static inline unsigned spin_lock_irqsave(spin_lock_t *lock)
{
#if IS_USED(MODULE_CORE_SMP)
    unsigned state = irq_local_disable();
    smp_raw_spin_lock(lock);
    return state;
#else
    (void)lock;
    return irq_disable();
#endif
}

/**
 * @brief   Release a spin lock and restore the interrupt state
 *
 * @param[in,out]   lock        spin lock to release
 * @param[in]       irq_state   return value of the matching call to
 *                              @ref spin_lock_irqsave
 */
static inline void spin_unlock_irqrestore(spin_lock_t *lock, unsigned irq_state)
{
#if IS_USED(MODULE_CORE_SMP)
    smp_raw_spin_unlock(lock);
    irq_local_restore(irq_state);
#else
    (void)lock;
    irq_restore(irq_state);
#endif
}

#ifdef __cplusplus
}
#endif

/** @} */
