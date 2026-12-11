/* SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0 */
/*
 * hal_time.c
 *
 * Description: contains the RIOT implementation of the hardware
 * abstraction layer interface for time-related functionality
 *
 */

#include "platform/hal_time.h"
#include "platform/hal_semaphore.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <ztimer.h>


void hal_time_init(void)
{
}

uint64_t hal_time_get_timestamp_s(void)
{
    return ztimer_now(ZTIMER_MSEC) / 1000U;
}

uint64_t hal_time_get_timestamp_ms(void)
{
    return ztimer_now(ZTIMER_MSEC);
}

uint64_t hal_time_get_timestamp_us(void)
{
    return ztimer_now(ZTIMER_MSEC) * 1000U;
}


uint64_t hal_time_get_system_time(void)
{
    return hal_time_get_timestamp_us();
}


void hal_time_print_log_time_string(void)
{
    uint32_t now_ms = ztimer_now(ZTIMER_MSEC);

    fprintf(stderr, "[%" PRIu32 ".%03" PRIu32 "] ",
            now_ms / 1000U, now_ms % 1000U);
}
