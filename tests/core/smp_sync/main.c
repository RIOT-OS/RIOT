/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test synchronization primitives across multiple cores
 *
 * Several threads that may run on any core increment shared counters with
 * plain (non-atomic) read-modify-write sequences, each protected by a
 * different primitive. Lost updates show missing mutual exclusion between
 * cores. Finally, a thread pinned to core 0 and one that may run anywhere
 * exchange messages.
 *
 * @author      crasbe
 * @}
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

#include "irq.h"
#include "msg.h"
#include "mutex.h"
#include "sched.h"
#include "smp.h"
#include "spin_lock.h"
#include "thread.h"

#ifndef WORKERS
#  define WORKERS       4
#endif
#ifndef ITERATIONS
#  define ITERATIONS    20000
#endif
#ifndef PINGPONGS
#  define PINGPONGS     10000
#endif

static char _stacks[WORKERS + 1][THREAD_STACKSIZE_DEFAULT];

static mutex_t _mutex = MUTEX_INIT;
static spin_lock_t _spin;
static volatile unsigned _cnt_mutex;
static volatile unsigned _cnt_spin;
static volatile unsigned _cnt_irq;
static atomic_uint _cores_seen;
static mutex_t _done = MUTEX_INIT_LOCKED;
static atomic_uint _workers_done;

/* a non-atomic increment with a window for the other cores to interfere */
static void _increment(volatile unsigned *cnt)
{
    unsigned val = *cnt;
    for (volatile unsigned i = 0; i < 10; i++) { }
    *cnt = val + 1;
}

static void *_worker(void *arg)
{
    (void)arg;

    for (unsigned i = 0; i < ITERATIONS; i++) {
        mutex_lock(&_mutex);
        _increment(&_cnt_mutex);
        mutex_unlock(&_mutex);

        unsigned state = spin_lock_irqsave(&_spin);
        _increment(&_cnt_spin);
        spin_unlock_irqrestore(&_spin, state);

        state = irq_disable();
        _increment(&_cnt_irq);
        irq_restore(state);

        atomic_fetch_or(&_cores_seen, 1U << sched_cpu_id());
    }

    if (atomic_fetch_add(&_workers_done, 1) == WORKERS - 1) {
        mutex_unlock(&_done);
    }
    return NULL;
}

static void *_echo(void *arg)
{
    (void)arg;
    msg_t msg;

    while (1) {
        msg_receive(&msg);
        msg.content.value++;
        msg_reply(&msg, &msg);
    }
    return NULL;
}

static bool _check(const char *name, unsigned val, unsigned expected)
{
    bool ok = val == expected;
    printf("%s: %u/%u [%s]\n", name, val, expected, ok ? "OK" : "LOST UPDATES");
    return ok;
}

int main(void)
{
    bool ok = true;

    printf("SMP sync test with %u cores, %u workers\n",
           (unsigned)SMP_CORE_NUMOF, (unsigned)WORKERS);

    for (unsigned i = 0; i < WORKERS; i++) {
        thread_create(_stacks[i], sizeof(_stacks[i]), THREAD_PRIORITY_MAIN + 1,
                      THREAD_CREATE_SMP, _worker, NULL, "worker");
    }
    mutex_lock(&_done);

    printf("workers ran on cores 0x%x\n", atomic_load(&_cores_seen));
    ok &= _check("mutex", _cnt_mutex, WORKERS * ITERATIONS);
    ok &= _check("spin lock", _cnt_spin, WORKERS * ITERATIONS);
    ok &= _check("irq_disable", _cnt_irq, WORKERS * ITERATIONS);

    /* main is pinned to core 0, the echo thread may run anywhere */
    kernel_pid_t echo = thread_create(_stacks[WORKERS], sizeof(_stacks[WORKERS]),
                                      THREAD_PRIORITY_MAIN - 1, THREAD_CREATE_SMP,
                                      _echo, NULL, "echo");
    unsigned replies = 0;
    for (unsigned i = 0; i < PINGPONGS; i++) {
        msg_t msg = { .content.value = i };
        msg_send_receive(&msg, &msg, echo);
        if (msg.content.value == i + 1) {
            replies++;
        }
    }
    ok &= _check("msg ping pong", replies, PINGPONGS);

    puts(ok ? "TEST PASSED" : "TEST FAILED");
    return 0;
}
