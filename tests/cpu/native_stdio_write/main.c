/*
 * SPDX-FileCopyrightText: 2026 Christopher Büchse <christopher.buechse@tuhh.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test that no output is lost if signals interrupt write()
 *
 * The test script doesn't read for a while, so write() blocks once the buffer
 * of the terminal is full and is interrupted by the signals of the timer.
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <stdbool.h>
#include <stdio.h>

#include "ztimer/periodic.h"

#define TEST_LINES      (500)
#define TEST_PERIOD_US  (1000)

static bool _tick(void *arg)
{
    (void)arg;
    return ZTIMER_PERIODIC_KEEP_GOING;
}

int main(void)
{
    static ztimer_periodic_t timer;

    ztimer_periodic_init(ZTIMER_USEC, &timer, _tick, NULL, TEST_PERIOD_US);
    ztimer_periodic_start(&timer);

    for (unsigned i = 0; i < TEST_LINES; i++) {
        printf("line %03u: the quick brown fox jumps over the lazy dog\n", i);
    }

    ztimer_periodic_stop(&timer);
    puts("DONE");

    return 0;
}
