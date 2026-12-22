/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup cpu_native
 * @brief   POSIX clocks and timers for Darwin hosts
 *
 * No version of Darwin provides timer_create(3), and clock_gettime(3) only
 * exists since macOS 10.12. Provide the subset of them used by RIOT native
 * on top of setitimer(2) and the Mach absolute time.
 */

#include <time.h>
#include <sys/time.h>

#ifdef __cplusplus
extern "C" {
#endif

struct sigevent;

#ifndef CLOCK_MONOTONIC
#  define TIME_DARWIN_CLOCK_GETTIME 1   /**< implemented in time_darwin.c */
/**
 * @name    POSIX clocks, missing before macOS 10.12
 * @{
 */
typedef int clockid_t;
#  define CLOCK_REALTIME    0
#  define CLOCK_MONOTONIC   6
int clock_gettime(clockid_t clock, struct timespec *ts);
/** @} */
#endif

/**
 * @name    POSIX timers
 *
 * There is only a single timer, which raises SIGALRM. The resolution is 1 us.
 * @{
 */
typedef int timer_t;

struct itimerspec {
    struct timespec it_interval;    /**< timer period, zero for one-shot */
    struct timespec it_value;       /**< time until expiration, zero to disarm */
};

int timer_create(clockid_t clock, struct sigevent *sevp, timer_t *timer);
int timer_settime(timer_t timer, int flags, const struct itimerspec *value,
                  struct itimerspec *old);
int timer_delete(timer_t timer);
/** @} */

#ifdef __cplusplus
}
#endif
