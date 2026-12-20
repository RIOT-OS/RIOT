/*
 * SPDX-FileCopyrightText: 2014 Martine Lenders <mlenders@inf.fu-berlin.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test msg_send_receive().
 *
 * @author      Martine Lenders <mlenders@inf.fu-berlin.de>
 * @author      René Kijewski <rene.kijewski@fu-berlin.de>
 * @author      Oliver Hahm <oliver.hahm@inria.fr>
 *
 * @}
 */

#include <stdio.h>

#include "cpu_conf.h"
#include "irq.h"
#include "mutex.h"
#include "sched.h"
#include "thread.h"
#include "time_units.h"

#if IS_USED(MODULE_PERIPH_TIMER)
#  include "periph/timer.h"
#endif

#define THREAD1_STACKSIZE   (THREAD_STACKSIZE_MAIN)
#define THREAD2_STACKSIZE   (THREAD_STACKSIZE_MAIN)

#ifndef TEST_EXECUTION_NUM
#  define TEST_EXECUTION_NUM (10)
#endif

/* number of timer interrupts during the invalid PID stress test */
#ifndef TEST_IRQ_NUM
#  define TEST_IRQ_NUM      (1000)
#endif

/* period of the timer interrupts during the invalid PID stress test */
#ifndef TEST_IRQ_PERIOD_US
#  define TEST_IRQ_PERIOD_US (100)
#endif

/* timer for the invalid PID stress test, must not be used by anything else */
#ifndef TEST_TIMER_DEV
#  define TEST_TIMER_DEV    TIMER_DEV(0)
#endif

/* frequency of TEST_TIMER_DEV */
#ifndef TEST_TIMER_FREQ
#  define TEST_TIMER_FREQ   (1000000LU)
#endif

static char thread1_stack[THREAD1_STACKSIZE];
static char thread2_stack[THREAD2_STACKSIZE];

static kernel_pid_t thread1_pid, thread2_pid;

static int counter1 = 0;
static int counter2 = 0;

static mutex_t _mtx = MUTEX_INIT_LOCKED;

#if IS_USED(MODULE_PERIPH_TIMER)
static char waker_stack[THREAD_STACKSIZE_SMALL];
static kernel_pid_t waker_pid;
static volatile unsigned irq_count;
static volatile unsigned lost_count;

static uint32_t _period_ticks;

static void _irq_cb(void *arg, int chan)
{
    (void)arg;
    (void)chan;

    /* switches to the waker thread when this ISR returns */
    thread_wakeup(waker_pid);
    irq_count++;

    /* Keep going until the main thread stops the timer: the main thread can
     * also be lost by other interrupts (e.g. USB) and needs a waker to be
     * found again. */
    timer_set(TEST_TIMER_DEV, 0, _period_ticks);
}

static void *waker(void *arg)
{
    thread_t *main_thread = arg;

    while (1) {
        thread_sleep();

        /* The main thread only calls msg_send_receive() with an invalid PID,
         * it must never be preempted while blocked: nothing would ever wake
         * it up again. Count it and put it back on the run queue, so the test
         * can report the result. */
        unsigned state = irq_disable();
        if (thread_get_status(main_thread) == STATUS_REPLY_BLOCKED) {
            lost_count++;
            sched_set_status(main_thread, STATUS_PENDING);
        }
        irq_restore(state);
    }

    return NULL;
}

/* An interrupt that schedules another thread while msg_send_receive() to an
 * invalid PID runs must not switch out the calling thread for good. The timer
 * interrupt becomes pending while msg_send_receive() has the interrupts
 * disabled and fires as soon as they are enabled again. */
static int test_invalid_pid_with_irqs(void)
{
    msg_t msg = { 0 };
    unsigned calls = 0;

    waker_pid = thread_create(waker_stack, sizeof(waker_stack),
                              THREAD_PRIORITY_MAIN - 1, 0, waker,
                              thread_get_active(), "waker");

    uint32_t freq = TEST_TIMER_FREQ;
#if IS_USED(MODULE_PERIPH_TIMER_QUERY_FREQS)
    freq = timer_get_closest_freq(TEST_TIMER_DEV, TEST_TIMER_FREQ);
#endif
    if (timer_init(TEST_TIMER_DEV, freq, _irq_cb, NULL) != 0) {
        puts("timer_init() failed, skipping the stress test.");
        return 0;
    }
    _period_ticks = (uint64_t)TEST_IRQ_PERIOD_US * freq / US_PER_SEC;
    if (_period_ticks == 0) {
        _period_ticks = 1;
    }
    timer_set(TEST_TIMER_DEV, 0, _period_ticks);

    int res = 0;
    while (irq_count < TEST_IRQ_NUM) {
        res = msg_send_receive(&msg, &msg, KERNEL_PID_LAST + 1);
        if (res != -1) {
            break;
        }
        calls++;
    }

    timer_stop(TEST_TIMER_DEV);
    timer_clear(TEST_TIMER_DEV, 0);

    if (res != -1) {
        puts("msg_send_receive() did not return -1 for invalid PID.");
        return -1;
    }

    printf("%u calls, %u interrupts, thread lost %u times\n",
           calls, irq_count, lost_count);

    return lost_count ? -1 : 0;
}
#else
static int test_invalid_pid_with_irqs(void)
{
    puts("periph_timer not available, skipping the stress test.");
    return 0;
}
#endif

static void *thread1(void *args)
{
    (void)args;

    msg_t msg_req, msg_resp;
    int success = 1;

    msg_resp.content.ptr = NULL;
    msg_req.content.ptr = &counter1;

    for (int i = 0; i < TEST_EXECUTION_NUM; i++) {
        msg_send_receive(&msg_req, &msg_resp, thread2_pid);

        if ((NULL == msg_resp.content.ptr) ||
            (&counter1 != ((int *) msg_req.content.ptr)) ||
            (counter1 != (*(int *) msg_resp.content.ptr)) ||
            (counter1 != (*(int *) msg_req.content.ptr))) {
            success = 0;
            break;
        }
    }

    if (success) {
        mutex_unlock(&_mtx);
    }
    else {
        puts("Test failed.");
    }

    return NULL;
}

static void *thread2(void *args)
{
    (void)args;

    msg_t msg_req, msg_resp;

    msg_resp.content.ptr = &counter2;

    for (int i = 0; i < TEST_EXECUTION_NUM; i++) {
        msg_receive(&msg_req);

        ++*(int *) msg_req.content.ptr;
        ++*(int *) msg_resp.content.ptr;
        printf("Incremented counters to %d and %d\n",
               *(int *) msg_req.content.ptr, *(int *) msg_resp.content.ptr);

        msg_reply(&msg_req, &msg_resp);
    }

    return NULL;
}

int main(void)
{
    msg_t msg = { 0 };

    /* Test lower PID boundary */
    int res = msg_send_receive(&msg, &msg, KERNEL_PID_FIRST - 1);
    if (res != -1) {
        puts("msg_send_receive() did not return -1 for invalid PID.");
        return -1;
    }

    /* Test upper PID boundary */
    res = msg_send_receive(&msg, &msg, KERNEL_PID_LAST + 1);
    if (res != -1) {
        puts("msg_send_receive() did not return -1 for invalid PID.");
        return -1;
    }

    /* Check that this thread was not put to @ref STATUS_REPLY_BLOCKED by accident */
    thread_yield();

    if (test_invalid_pid_with_irqs() != 0) {
        puts("Test failed.");
        return -1;
    }

    thread2_pid = thread_create(thread2_stack, THREAD2_STACKSIZE, THREAD_PRIORITY_MAIN - 2,
                                0, thread2, NULL, "thread2");
    thread1_pid = thread_create(thread1_stack, THREAD1_STACKSIZE, THREAD_PRIORITY_MAIN - 1,
                                0, thread1, NULL, "thread1");

    /* Wait for thread1 to unlock the mutex on success */
    mutex_lock(&_mtx);

    /* Test PID of stopped thread */
    res = msg_send_receive(&msg, &msg, thread1_pid);
    if (res != -1) {
        puts("msg_send_receive() did not return -1 for invalid PID.");
        return -1;
    }

    /* Check that this thread was not put to @ref STATUS_REPLY_BLOCKED by accident */
    thread_yield();

    puts("Test successful.");

    return 0;
}
