/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    core_smp    Multi-Core Support
 * @ingroup     core
 * @brief       Symmetric multiprocessing (SMP): run threads on multiple CPU
 *              cores
 *
 * With the module `core_smp`, RIOT schedules threads on all cores of CPUs
 * that provide the feature `cpu_smp`. The number of cores used can be
 * limited with @ref CONFIG_CORE_SMP_NUMOF.
 *
 * ## Which threads run in parallel?
 *
 * By default, a thread is pinned to core 0. All threads that are not
 * explicitly marked therefore never run in parallel to each other, so
 * existing code keeps working unchanged. Threads created with
 * @ref THREAD_CREATE_SMP may run on any core and thus in parallel to all
 * other threads. Only use that flag for threads that are safe to run
 * concurrently, i.e. that properly protect all data they share with others.
 *
 * Every core has its own idle thread, pinned to that core.
 *
 * ## Interrupts
 *
 * Peripheral interrupts are handled by core 0, the core drivers are
 * initialized on. Interrupt service routines can thus rely on interrupting a
 * thread of core 0, e.g. to round-robin it with @ref thread_yield. Other cores
 * only receive inter-processor interrupts to reschedule.
 *
 * ## Locking
 *
 * @ref irq_disable acts as a big kernel lock: besides disabling interrupts
 * on the calling core, it excludes all other cores that call
 * @ref irq_disable. Interrupt service routines run with that lock held as
 * well. This keeps all code written for single-core systems correct, but
 * serializes the cores. Prefer @ref core_spin_lock, @ref mutex_t or
 * @ref sys_atomic_utils in new code, and @ref irq_local_disable for
 * timing critical sequences that only need to keep the calling core from
 * being interrupted.
 *
 * ## Architecture interface
 *
 * A CPU providing the feature `cpu_smp` defines @ref CPU_CORE_NUMOF_MAX in
 * its `cpu_conf.h` and provides a header `smp_arch.h` that implements:
 *
 * - `static inline unsigned smp_arch_core_id(void)`: ID of the calling core
 * - `void smp_arch_core_start(unsigned core)`: start the given core, which
 *   then has to call @ref kernel_init_secondary
 * - `void smp_arch_core_notify(unsigned core)`: interrupt the given core, so
 *   that it performs a pending context switch (inter-processor interrupt)
 * - `static inline void smp_arch_relax(void)`: called while waiting for a lock
 * - the `irq_local_*()` functions of @ref core_irq
 *
 * CPUs without atomic read-modify-write instructions (e.g. ARMv6-M) define
 * `HAVE_SMP_ARCH_RAW_SPIN` and implement
 * `static inline bool smp_arch_raw_spin_trylock(unsigned char *locked)` and
 * `static inline void smp_arch_raw_spin_unlock(unsigned char *locked)`, e.g.
 * using hardware spin locks. Otherwise, the compiler's atomic built-ins are
 * used, which must not fall back to library calls (those disable interrupts,
 * i.e. take the big kernel lock).
 *
 * Optionally, `smp_arch.h` may define `HAVE_SMP_ARCH_THREAD_GET_ACTIVE` and
 * `static inline thread_t *smp_arch_thread_get_active(void)` to provide a
 * faster way to look up the running thread than the generic one, which reads
 * the scheduler state with interrupts disabled on the calling core.
 *
 * @{
 *
 * @file
 * @brief       Multi-core support
 *
 * @author      crasbe
 */

#include <assert.h>
#include <stdbool.h>

#include "compiler_hints.h"
#include "cpu_conf.h"
#include "modules.h"

#ifdef __cplusplus
extern "C" {
#endif

#if IS_USED(MODULE_CORE_SMP) || DOXYGEN
/**
 * @brief   Number of CPU cores RIOT schedules threads on
 *
 * Defaults to all cores of the CPU (@ref CPU_CORE_NUMOF_MAX).
 */
#  ifndef CONFIG_CORE_SMP_NUMOF
#    define CONFIG_CORE_SMP_NUMOF   CPU_CORE_NUMOF_MAX
#  endif

/**
 * @brief   Number of CPU cores the scheduler manages
 *
 * This is @ref CONFIG_CORE_SMP_NUMOF with the module `core_smp` and 1
 * otherwise.
 */
#  define SMP_CORE_NUMOF            (CONFIG_CORE_SMP_NUMOF)

/**
 * @brief   Bit mask of all cores
 */
#  define SMP_CORE_MASK_ALL         ((1U << SMP_CORE_NUMOF) - 1)

static_assert(SMP_CORE_NUMOF >= 1, "CONFIG_CORE_SMP_NUMOF must be at least 1");
static_assert(SMP_CORE_NUMOF <= CPU_CORE_NUMOF_MAX,
              "CONFIG_CORE_SMP_NUMOF exceeds the number of CPU cores");
static_assert(SMP_CORE_NUMOF <= 8, "at most 8 cores are supported");

#  ifndef DOXYGEN
#    include "smp_arch.h"   /* IWYU pragma: export */
#  endif

/**
 * @brief   Raw spin lock, the building block of @ref core_spin_lock and of
 *          the big kernel lock
 *
 * All zeros means unlocked. It does not touch the interrupt state, so it must
 * only be acquired with interrupts disabled on the calling core.
 */
typedef struct {
    unsigned char locked;   /**< nonzero while held */
} smp_raw_spin_t;

/**
 * @brief   Try to acquire a raw spin lock without waiting
 *
 * @param[in,out]   lock    lock to acquire
 *
 * @retval  true    the lock has been acquired
 * @retval  false   the lock is held by someone else
 */
static inline bool smp_raw_spin_trylock(smp_raw_spin_t *lock)
{
#  ifdef HAVE_SMP_ARCH_RAW_SPIN
    return smp_arch_raw_spin_trylock(&lock->locked);
#  else
    /* Compare and swap rather than test and set: a held lock must not be
     * written. Otherwise, an unlock (a plain store) on another core between
     * the exclusive load and store could be overwritten, e.g. on the RP2350,
     * whose global exclusive monitor does not observe plain stores. */
    unsigned char expected = 0;
    return __atomic_compare_exchange_n(&lock->locked, &expected, 1, false,
                                       __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
#  endif
}

/**
 * @brief   Acquire a raw spin lock, wait for it if necessary
 *
 * @param[in,out]   lock    lock to acquire
 */
static inline void smp_raw_spin_lock(smp_raw_spin_t *lock)
{
    while (!smp_raw_spin_trylock(lock)) {
        /* only read while waiting, to not bounce the cache line */
        while (__atomic_load_n(&lock->locked, __ATOMIC_RELAXED)) {
            smp_arch_relax();
        }
    }
}

/**
 * @brief   Release a raw spin lock
 *
 * @param[in,out]   lock    lock to release
 */
static inline void smp_raw_spin_unlock(smp_raw_spin_t *lock)
{
#  ifdef HAVE_SMP_ARCH_RAW_SPIN
    smp_arch_raw_spin_unlock(&lock->locked);
#  else
    __atomic_clear(&lock->locked, __ATOMIC_RELEASE);
#  endif
}

/**
 * @brief   Acquire the big kernel lock for the calling core
 *
 * Interrupt entry code of the architecture calls this, so that interrupt
 * service routines are excluded from code running with @ref irq_disable on
 * other cores, just like on a single core.
 *
 * @pre     Interrupts are disabled on the calling core
 *
 * @retval  true    the lock has been acquired, pass to @ref smp_bkl_release
 * @retval  false   the calling core already held the lock
 */
bool smp_bkl_acquire(void);

/**
 * @brief   Release the big kernel lock if it was acquired by
 *          @ref smp_bkl_acquire
 *
 * @param[in]   taken   return value of @ref smp_bkl_acquire
 */
void smp_bkl_release(bool taken);

/**
 * @brief   Check if the calling core holds the big kernel lock
 *
 * @return  true if the lock is held by the calling core
 */
bool smp_bkl_is_held(void);

/**
 * @brief   Initialize and start the scheduler on a secondary core
 *
 * Called by the architecture code on core @p core after it has been started
 * via `smp_arch_core_start()` and the core specific hardware (e.g. its
 * interrupt controller and stack pointers) has been set up.
 *
 * @param[in]   core    ID of the calling core
 */
NORETURN void kernel_init_secondary(unsigned core);

#else
#  define SMP_CORE_NUMOF            (1U)
#  define SMP_CORE_MASK_ALL         (1U)
#endif

#ifdef __cplusplus
}
#endif

/** @} */
