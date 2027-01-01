/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Basic test for multi-core support
 *
 * Two threads of the same priority busy loop without ever yielding. On a
 * single core, only one of them would make progress. With multiple cores,
 * both have to make progress at the same time. A third thread that is not
 * marked with THREAD_CREATE_SMP must only ever run on core 0.
 *
 * @author      crasbe
 * @}
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

#include "sched.h"
#include "smp.h"
#include "thread.h"
#include "ztimer.h"

#define BUSY_THREADS    2
#define RUN_MS          200

static char _stacks[BUSY_THREADS + 1][THREAD_STACKSIZE_DEFAULT];
static atomic_uint _counter[BUSY_THREADS];
static atomic_uint _cores_seen[BUSY_THREADS];
static atomic_uint _pinned_cores_seen;
static atomic_bool _stop;

static void *_busy(void *arg)
{
    unsigned idx = (uintptr_t)arg;

    while (!atomic_load(&_stop)) {
        atomic_fetch_add(&_counter[idx], 1);
        atomic_fetch_or(&_cores_seen[idx], 1U << sched_cpu_id());
    }
    return NULL;
}

static void *_pinned(void *arg)
{
    (void)arg;

    while (!atomic_load(&_stop)) {
        atomic_fetch_or(&_pinned_cores_seen, 1U << sched_cpu_id());
        thread_yield();
    }
    return NULL;
}

int main(void)
{
    printf("SMP test with %u cores\n", (unsigned)SMP_CORE_NUMOF);

    for (unsigned i = 0; i < BUSY_THREADS; i++) {
        thread_create(_stacks[i], sizeof(_stacks[i]), THREAD_PRIORITY_MAIN + 1,
                      THREAD_CREATE_SMP, _busy, (void *)(uintptr_t)i, "busy");
    }
    thread_create(_stacks[BUSY_THREADS], sizeof(_stacks[BUSY_THREADS]),
                  THREAD_PRIORITY_MAIN + 1, 0, _pinned, NULL, "pinned");

    ztimer_sleep(ZTIMER_MSEC, RUN_MS);

    /* take a snapshot, then check that both are still progressing */
    unsigned before[BUSY_THREADS];
    for (unsigned i = 0; i < BUSY_THREADS; i++) {
        before[i] = atomic_load(&_counter[i]);
    }
    ztimer_sleep(ZTIMER_MSEC, RUN_MS);
    atomic_store(&_stop, true);

    bool ok = true;
    for (unsigned i = 0; i < BUSY_THREADS; i++) {
        unsigned after = atomic_load(&_counter[i]);
        printf("busy %u: %u -> %u, cores 0x%x\n", i, before[i], after,
               atomic_load(&_cores_seen[i]));
        if (after == before[i]) {
            ok = false;
        }
    }
    printf("pinned: cores 0x%x\n", atomic_load(&_pinned_cores_seen));
    if (atomic_load(&_pinned_cores_seen) != 1) {
        ok = false;
    }

    puts(ok ? "TEST PASSED" : "TEST FAILED");
    return 0;
}
