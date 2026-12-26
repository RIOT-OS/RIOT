/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test thread_set_affinity() with multiple cores
 *
 * @author      crasbe
 * @}
 */

#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

#include "sched.h"
#include "smp.h"
#include "thread.h"
#include "ztimer.h"

/* number of times main moves to the next core while all cores are busy */
#ifndef MIGRATIONS
#  define MIGRATIONS    (10000U)
#endif

static char _stack[THREAD_STACKSIZE_DEFAULT];
static char _yielder_stacks[SMP_CORE_NUMOF][THREAD_STACKSIZE_DEFAULT];
static atomic_uint _worker_cores;
static atomic_bool _stop;
static bool _ok = true;

static void _check(const char *what, bool cond)
{
    printf("%s: [%s]\n", what, cond ? "OK" : "FAILED");
    _ok &= cond;
}

/* busy loop recording the cores it runs on, never yields */
static void *_worker(void *arg)
{
    (void)arg;
    while (!atomic_load(&_stop)) {
        atomic_fetch_or(&_worker_cores, 1U << sched_cpu_id());
    }
    return NULL;
}

/* keeps running the scheduler on the core it is pinned to */
static void *_yielder(void *arg)
{
    (void)arg;
    while (!atomic_load(&_stop)) {
        thread_yield();
    }
    /* don't exit: the stack usage would be printed in parallel to main */
    thread_sleep();
    return NULL;
}

/* Move main between the cores while the scheduler keeps running on all of them:
 * the new core must not select main before the old core has switched away from
 * it, main would run on both cores otherwise. */
static bool _migrate_under_load(void)
{
    kernel_pid_t me = thread_getpid();
    bool ok = true;

    atomic_store(&_stop, false);
    for (unsigned core = 0; core < SMP_CORE_NUMOF; core++) {
        kernel_pid_t pid = thread_create(_yielder_stacks[core],
                                         sizeof(_yielder_stacks[core]),
                                         THREAD_PRIORITY_MAIN + 1,
                                         THREAD_CREATE_SLEEPING, _yielder, NULL,
                                         "yielder");
        thread_set_affinity(pid, 1U << core);
        thread_wakeup(pid);
    }

    for (unsigned i = 1; i <= MIGRATIONS; i++) {
        unsigned core = i % SMP_CORE_NUMOF;
        ok &= (thread_set_affinity(me, 1U << core) == 0)
              && (sched_cpu_id() == core);
    }

    ok &= (thread_set_affinity(me, 1) == 0) && (sched_cpu_id() == 0);
    atomic_store(&_stop, true);
    return ok;
}

int main(void)
{
    char buf[48];

    printf("Affinity test with %u cores\n", (unsigned)SMP_CORE_NUMOF);
    kernel_pid_t me = thread_getpid();

    /* invalid arguments */
    _check("empty mask rejected", thread_set_affinity(me, 0) == -EINVAL);
    _check("nonexistent core rejected",
           thread_set_affinity(me, 1U << SMP_CORE_NUMOF) == -EINVAL);
    _check("invalid pid rejected",
           thread_set_affinity(KERNEL_PID_LAST + 1, 1) == -EINVAL);
    if (SMP_CORE_NUMOF > 2) {
        _check("partial mask not supported", thread_set_affinity(me, 0x3) == -ENOTSUP);
    }

    /* move main to every core and back, the move takes effect right away */
    for (unsigned core = 0; core < SMP_CORE_NUMOF; core++) {
        int res = thread_set_affinity(me, 1U << core);
        unsigned now = sched_cpu_id();
        snprintf(buf, sizeof(buf), "main on core %u", core);
        _check(buf, (res == 0) && (now == core));
    }
    _check("main back on core 0",
           (thread_set_affinity(me, 1) == 0) && (sched_cpu_id() == 0));

    /* pin a busy worker of lower priority to the last core: it must run
     * there only, as main is sleeping */
    unsigned last = SMP_CORE_NUMOF - 1;
    kernel_pid_t worker = thread_create(_stack, sizeof(_stack),
                                        THREAD_PRIORITY_MAIN + 1,
                                        THREAD_CREATE_SLEEPING, _worker, NULL,
                                        "worker");
    thread_set_affinity(worker, 1U << last);
    thread_wakeup(worker);
    ztimer_sleep(ZTIMER_MSEC, 50);
    _check("worker pinned to last core",
           atomic_load(&_worker_cores) == (1U << last));

    /* move the running worker to core 0 */
    thread_set_affinity(worker, 1);
    ztimer_sleep(ZTIMER_MSEC, 10);
    atomic_store(&_worker_cores, 0);
    ztimer_sleep(ZTIMER_MSEC, 50);
    _check("running worker moved to core 0", atomic_load(&_worker_cores) == 1);

    /* allow all cores: it may move, but must keep running */
    thread_set_affinity(worker, SMP_CORE_MASK_ALL);
    atomic_store(&_worker_cores, 0);
    ztimer_sleep(ZTIMER_MSEC, 50);
    _check("worker runs with all cores allowed", atomic_load(&_worker_cores) != 0);

    atomic_store(&_stop, true);
    ztimer_sleep(ZTIMER_MSEC, 10);

    _check("main moved between busy cores", _migrate_under_load());

    puts(_ok ? "TEST PASSED" : "TEST FAILED");
    return 0;
}
