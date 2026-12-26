/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's time.h, adds POSIX clocks and timers
 *
 * No version of macOS provides timer_create(3), and clock_gettime(3) only
 * exists since macOS 10.12. Provide the subset of them used by RIOT native
 * on top of setitimer(2) and the Mach absolute time.
 */

/* the host's header may be included repeatedly on purpose */
#include_next <time.h>

#ifndef NATIVE_DARWIN_COMPAT_TIME_H
#define NATIVE_DARWIN_COMPAT_TIME_H     /**< include guard of the additions */

#include <AvailabilityMacros.h>

#ifdef __cplusplus
extern "C" {
#endif

struct sigevent;

/* newer SDKs have the declarations even if building for an older version */
#if (MAC_OS_X_VERSION_MIN_REQUIRED < 101200) && !defined(CLOCK_MONOTONIC)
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
 * @retval  0 on success
 * @retval  -1 on error, `errno` is set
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
 * @retval  0 on success
 * @retval  -1 on error, `errno` is set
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
 * @retval  0 on success
 * @retval  -1 on error, `errno` is set
 */
int timer_settime(timer_t timer, int flags, const struct itimerspec *value,
                  struct itimerspec *old);

/**
 * @brief   Delete a timer
 *
 * @param[in]  timer    timer to stop
 *
 * @retval  0 on success
 * @retval  -1 on error, `errno` is set
 */
int timer_delete(timer_t timer);
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* NATIVE_DARWIN_COMPAT_TIME_H */
