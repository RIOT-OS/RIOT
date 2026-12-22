/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @addtogroup  cpu_native
 * @{
 *
 * @file
 * @brief       Multi-core support of native
 *
 * Every RIOT thread is backed by a host thread. A core is emulated by the
 * permission to run: with N cores, up to N host threads run at the same time.
 * When a core is handed over to another thread, the core ID is passed along
 * and stored in the thread local variable @ref _native_core.
 *
 * Inter-processor interrupts are delivered as `SIGUSR2` directly to the host
 * thread running on the target core.
 *
 * @author      crasbe
 */

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Signal used as inter-processor interrupt
 */
#define NATIVE_SIG_IPI      SIGUSR2

/**
 * @brief   Core the calling host thread is running on
 */
extern __thread unsigned _native_core;

/**
 * @brief   RIOT thread backed by the calling host thread, NULL if the host
 *          thread does not back a RIOT thread
 */
extern __thread struct _thread *_native_riot_thread;

/**
 * @brief   Let other host threads run while waiting for a lock
 */
void _native_smp_relax(void);

/* implementation of the architecture interface documented in smp.h */
#ifndef DOXYGEN
static inline unsigned smp_arch_core_id(void)
{
    return _native_core;
}

static inline void smp_arch_relax(void)
{
    _native_smp_relax();
}

void smp_arch_core_start(unsigned core);

void smp_arch_core_notify(unsigned core);

/* A host thread always backs the same RIOT thread, no matter on which core it
 * runs. So the running thread can be looked up without disabling interrupts.
 * Host threads that don't back a RIOT thread (only used during boot) can't
 * change their core. */
#define HAVE_SMP_ARCH_THREAD_GET_ACTIVE
static inline struct _thread *smp_arch_thread_get_active(void)
{
    extern volatile struct _thread *sched_active_thread[];

    if (_native_riot_thread) {
        return _native_riot_thread;
    }
    return (struct _thread *)sched_active_thread[_native_core];
}
#endif /* DOXYGEN */

#ifdef __cplusplus
}
#endif

/** @} */
