/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   POSIX clocks and timers for Darwin hosts
 */

#ifdef __APPLE__

/* Don't include any RIOT headers besides time_darwin.h here, thread_t of the
 * Mach headers conflicts with the one of RIOT. */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <mach/mach_time.h>

#include "time_darwin.h"

#define US_PER_S    (1000000)
#define NS_PER_S    (1000000000ULL)
#define NS_PER_US_  (1000)

#ifdef TIME_DARWIN_CLOCK_GETTIME
int clock_gettime(clockid_t clock, struct timespec *ts)
{
    if (clock == CLOCK_REALTIME) {
        struct timeval tv;
        if (gettimeofday(&tv, NULL) == -1) {
            return -1;
        }
        ts->tv_sec = tv.tv_sec;
        ts->tv_nsec = tv.tv_usec * NS_PER_US_;
        return 0;
    }
    if (clock != CLOCK_MONOTONIC) {
        errno = EINVAL;
        return -1;
    }

    static mach_timebase_info_data_t tb;
    if (tb.denom == 0) {
        mach_timebase_info(&tb);
    }

    /* The time base may be a large fraction (e.g. 1000000000 / 41620997 on
     * PowerPC), so split the value to not overflow the multiplication:
     * ticks = hi * denom + lo   =>   ns = hi * numer + lo * numer / denom */
    uint64_t ticks = mach_absolute_time();
    uint64_t ns = (ticks / tb.denom) * tb.numer
                + (ticks % tb.denom) * tb.numer / tb.denom;
    ts->tv_sec = ns / NS_PER_S;
    ts->tv_nsec = ns % NS_PER_S;
    return 0;
}
#endif

static struct timeval _to_timeval(const struct timespec *ts)
{
    /* round up, a non-zero time must not disarm the timer */
    struct timeval tv = {
        .tv_sec = ts->tv_sec,
        .tv_usec = (ts->tv_nsec + NS_PER_US_ - 1) / NS_PER_US_,
    };
    if (tv.tv_usec >= US_PER_S) {
        tv.tv_sec++;
        tv.tv_usec -= US_PER_S;
    }
    return tv;
}

int timer_create(clockid_t clock, struct sigevent *sevp, timer_t *timer)
{
    (void)clock;
    if (sevp != NULL) {
        /* only the default notification via SIGALRM is supported */
        errno = ENOTSUP;
        return -1;
    }
    *timer = ITIMER_REAL;
    return 0;
}

int timer_settime(timer_t timer, int flags, const struct itimerspec *value,
                  struct itimerspec *old)
{
    struct itimerval prev;
    struct itimerval next = {
        .it_interval = _to_timeval(&value->it_interval),
        .it_value = _to_timeval(&value->it_value),
    };

    if (flags != 0) {
        /* absolute timeouts are not supported */
        errno = EINVAL;
        return -1;
    }
    if (setitimer(timer, &next, &prev) == -1) {
        return -1;
    }
    if (old != NULL) {
        old->it_interval.tv_sec = prev.it_interval.tv_sec;
        old->it_interval.tv_nsec = prev.it_interval.tv_usec * NS_PER_US_;
        old->it_value.tv_sec = prev.it_value.tv_sec;
        old->it_value.tv_nsec = prev.it_value.tv_usec * NS_PER_US_;
    }
    return 0;
}

int timer_delete(timer_t timer)
{
    static const struct itimerval zero;
    return setitimer(timer, &zero, NULL);
}

#endif /* __APPLE__ */

typedef int dont_be_pedantic;
