/*
 * SPDX-FileCopyrightText: 2025 ML!PA Consulting GmbH
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @brief       Test for the walltime module with time change notifications
 *
 * @author      Benjamin Valentin <benjamin.valentin@ml-pa.com>
 *
 */

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>

#include "shell.h"
#include "time_units.h"
#include "fmt.h"
#include "rtc_utils.h"
#include "walltime.h"
#include "ztimer.h"

static void _time_change_cb(void *ctx, int32_t diff_sec, int16_t diff_ms)
{
    (void)ctx;
    printf("time changed by %d sec, %d ms\n", (int)diff_sec, (int)diff_ms);
}

static void _echo_cb(void *ctx, int32_t diff_sec, int16_t diff_ms)
{
    (void)diff_sec;
    (void)diff_ms;

    puts(ctx);
}

static void _add_and_remove_dummy_cb(void)
{
    walltime_change_sub_t sub_a = {
        .cb = _echo_cb,
        .ctx = "Dummy callback A",
    };
    walltime_change_sub_t sub_b = {
        .cb = _echo_cb,
        .ctx = "Dummy callback B",
    };

    walltime_change_subscribe(&sub_a);
    walltime_change_subscribe(&sub_b);

    walltime_change_unsubscribe(&sub_a);
    walltime_change_unsubscribe(&sub_b);
}

#define TEST_RES(res, func)                                         \
    if (res < 0) {                                                  \
        printf(func " failed (%d) on line %u\n", res, __LINE__);    \
        goto fail;                                                  \
    }

static void _unlock(void *ctx)
{
    mutex_unlock(ctx);
}

static int _cmd_test(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    struct tm now, expect;
    uint16_t ms;
    int res;
    uint32_t res32;
    time_t res3264; /* time_t can be 32-bit or 64-bit */

    res = scn_time_tm_iso8601(&expect, "2020-01-01 12:34:56", ' ');
    TEST_RES(res, "parse time");
    res = walltime_set(&expect);
    TEST_RES(res, "walltime_set()");
    res = walltime_get(&now, NULL);
    TEST_RES(res, "walltime_get()");
    res = rtc_tm_compare(&now, &expect);
    TEST_RES(res, "rtc_tm_compare()");

    res = scn_time_tm_iso8601(&expect, "2046-01-01 12:34:56", ' ');
    TEST_RES(res, "parse time");
    res = walltime_set(&expect);
    TEST_RES(res, "walltime_set()");
    res = walltime_get(&now, NULL);
    TEST_RES(res, "walltime_get()");
    res = rtc_tm_compare(&now, &expect);
    TEST_RES(res, "rtc_tm_compare()");

    ztimer_sleep(ZTIMER_MSEC, 1000);
    res = walltime_set(&expect);
    TEST_RES(res, "walltime_set()");
    res32 = walltime_get_riot(&ms);
    if (res32 == 0) {
        printf("walltime_get_riot() failed (-%"PRIu16") on line %u\n",
               (UINT16_MAX - ms), __LINE__);
        goto fail;
    }
    if (res32 != rtc_mktime(&expect)) {
        printf("walltime_get_riot() timestamp mismatch, got: %"PRIu32", expected: %"PRIu32"\n",
               res32, rtc_mktime(&expect));
        goto fail;
    }

    ztimer_sleep(ZTIMER_MSEC, 1000);
    res = walltime_set(&expect);
    TEST_RES(res, "walltime_set()");
    res3264 = walltime_get_unix(&ms);
    if (res3264 == 0) {
        printf("walltime_get_unix() failed (-%"PRIu16") on line %u\n",
               (UINT16_MAX - ms), __LINE__);
        goto fail;
    }
    if (res3264 != mktime(&expect)) {
        /* support for printing 64 bit integers is disabled by default */
#if IS_USED(MODULE_PRINTF_LONG_LONG)
        printf("walltime_get_unix() timestamp mismatch, got: %"PRIu64", expected: %"PRIu64"\n",
               (uint64_t)res3264, (uint64_t)mktime(&expect));
#else
        printf("walltime_get_unix() timestamp mismatch, got: %"PRIu32", expected: %"PRIu32"\n",
               (uint32_t)res3264, (uint32_t)mktime(&expect));
        puts("(Timestamps capped to 32 bits, add USEMODULE+=printf_long_long).");
#endif
        goto fail;
    }

    mutex_t lock = MUTEX_INIT_LOCKED;
    uint32_t now_ms = ztimer_now(ZTIMER_MSEC);

    now.tm_sec += 5;
    res = walltime_set_alarm(&now, _unlock, &lock);
    if (res != -ENOTSUP) {
        TEST_RES(res, "walltime_set_alarm()");

        struct tm alarm;
        res = walltime_get_alarm(&alarm);
        if (res != -ENOTSUP) {
            TEST_RES(res, "walltime_get_alarm()");
            res = rtc_tm_compare(&now, &alarm);
            TEST_RES(res, "rtc_tm_compare()");
        }

        puts("wait for alarm");

        res = ztimer_mutex_lock_timeout(ZTIMER_MSEC, &lock, 6 * MS_PER_SEC);
        TEST_RES(res, "wait for alarm");

        int diff = 5 * MS_PER_SEC - (ztimer_now(ZTIMER_MSEC) - now_ms);
        if (diff < -1000) {
            printf("alarm %d ms early\n", -diff);
            goto fail;
        }
    }

    puts("TEST PASSED");
    return res;
fail:
    puts("TEST FAILED");
    return res;
}
SHELL_COMMAND(test, "test the walltime backend", _cmd_test);

int main(void)
{
    _add_and_remove_dummy_cb();

    static walltime_change_sub_t sub = {
        .cb = _time_change_cb,
    };
    walltime_change_subscribe(&sub);

    char line_buf[SHELL_DEFAULT_BUFSIZE];
    shell_run(NULL, line_buf, SHELL_DEFAULT_BUFSIZE);

    return 0;
}
