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
typedef int clockid_t;                  /**< clock identifier */
#  define CLOCK_REALTIME    0           /**< wall clock time */
#  define CLOCK_MONOTONIC   6           /**< monotonic time since boot */

/**
 * @brief   Get the current time of a clock
 *
 * @param[in]  clock    @ref CLOCK_REALTIME or @ref CLOCK_MONOTONIC
 * @param[out] ts       current time
 *
 * @return  0 on success
 * @return  -1 on error, `errno` is set
 */
int clock_gettime(clockid_t clock, struct timespec *ts);
/** @} */
#endif

/**
 * @name    POSIX timers
 *
 * There is only a single timer, which raises SIGALRM. The resolution is 1 us.
 * @{
 */
typedef int timer_t;                    /**< timer identifier */

/**
 * @brief   Period and expiration of a timer
 */
struct itimerspec {
    struct timespec it_interval;    /**< timer period, zero for one-shot */
    struct timespec it_value;       /**< time until expiration, zero to disarm */
};

/**
 * @brief   Create a timer
 *
 * @param[in]  clock    ignored
 * @param[in]  sevp     must be `NULL`, only the notification via SIGALRM is
 *                      supported
 * @param[out] timer    identifier of the timer
 *
 * @return  0 on success
 * @return  -1 on error, `errno` is set
 */
int timer_create(clockid_t clock, struct sigevent *sevp, timer_t *timer);

/**
 * @brief   Start or stop a timer
 *
 * @param[in]  timer    timer to set
 * @param[in]  flags    must be 0, absolute timeouts are not supported
 * @param[in]  value    new period and expiration
 * @param[out] old      previous period and expiration, may be `NULL`
 *
 * @return  0 on success
 * @return  -1 on error, `errno` is set
 */
int timer_settime(timer_t timer, int flags, const struct itimerspec *value,
                  struct itimerspec *old);

/**
 * @brief   Delete a timer
 *
 * @param[in]  timer    timer to stop
 *
 * @return  0 on success
 * @return  -1 on error, `errno` is set
 */
int timer_delete(timer_t timer);
/** @} */

#ifdef __cplusplus
}
#endif
