/*
 * SPDX-FileCopyrightText: 2026 crasbe
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test application for the spin lock API
 *
 * @author      crasbe
 * @}
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

#include "irq.h"
#include "spin_lock.h"
#include "timex.h"
#include "ztimer.h"

#define DELAY_US    (10U * US_PER_MS)

static struct {
    spin_lock_t lock;
    /* volatile, so that the compiler keeps the accesses in the order and
     * at the place they are written, see _run() */
    volatile unsigned a;
    volatile unsigned b;
    volatile unsigned a_in_isr;
    volatile unsigned b_in_isr;
} _shared;

static spin_lock_t _other;
static atomic_bool _isr_done;

static void _busy_delay(void)
{
    uint32_t start = ztimer_now(ZTIMER_USEC);
    while (ztimer_now(ZTIMER_USEC) - start < DELAY_US) { }
}

static void _timer_cb(void *arg)
{
    (void)arg;
    unsigned state = spin_lock_irqsave(&_shared.lock);
    _shared.a_in_isr = _shared.a;
    _shared.b_in_isr = _shared.b;
    spin_unlock_irqrestore(&_shared.lock, state);
    atomic_store(&_isr_done, true);
}

static void _result(const char *name, bool success)
{
    printf("%s: [%s]\n", name, success ? "SUCCESS" : "FAILURE");
}

/* Set a, wait while the timer fires, then set b. With @p locked, the lock is
 * held across the whole sequence. */
static void _run(ztimer_t *timer, unsigned val, bool locked)
{
    unsigned state = 0;

    atomic_store(&_isr_done, false);
    ztimer_set(ZTIMER_USEC, timer, DELAY_US / 2);
    if (locked) {
        state = spin_lock_irqsave(&_shared.lock);
    }
    _shared.a = val;
    _busy_delay();
    _shared.b = val;
    if (locked) {
        spin_unlock_irqrestore(&_shared.lock, state);
    }
    while (!atomic_load(&_isr_done)) { }
}

int main(void)
{
    ztimer_t timer = { .callback = _timer_cb };
    bool ok = true;
    bool res;

    puts("Test for the spin lock API\n");

    /* the lock disables IRQs and unlocking restores the previous state */
    bool en_before = irq_is_enabled();
    unsigned state = spin_lock_irqsave(&_shared.lock);
    bool en_locked = irq_is_enabled();
    spin_unlock_irqrestore(&_shared.lock, state);
    bool en_after = irq_is_enabled();
    res = en_before && !en_locked && en_after;
    _result("IRQ state tracking", res);
    ok &= res;

    /* two different locks nest, IRQs are only enabled after the outer one
     * has been released */
    unsigned outer = spin_lock_irqsave(&_shared.lock);
    unsigned inner = spin_lock_irqsave(&_other);
    bool en_inner = irq_is_enabled();
    spin_unlock_irqrestore(&_other, inner);
    bool en_between = irq_is_enabled();
    spin_unlock_irqrestore(&_shared.lock, outer);
    res = !en_inner && !en_between && irq_is_enabled();
    _result("Nested locks", res);
    ok &= res;

    /* sanity check of the test itself: without the lock, the timer fires
     * between setting a and b */
    _run(&timer, 1, false);
    res = (_shared.a_in_isr == 1) && (_shared.b_in_isr == 0);
    _result("ISR runs without lock", res);
    ok &= res;

    /* with the lock held, the ISR is deferred until both are set */
    _run(&timer, 2, true);
    res = (_shared.a_in_isr == 2) && (_shared.b_in_isr == 2);
    _result("ISR deferred while lock held", res);
    ok &= res;

    puts(ok ? "TEST PASSED" : "TEST FAILED");

    return 0;
}
