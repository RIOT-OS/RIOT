/*
 * SPDX-FileCopyrightText: 2025 ML!PA Consulting GmbH
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     sys_walltime
 * @{
 *
 * @file
 * @brief       Wall-Clock time access
 *
 * @author      Benjamin Valentin <benjamin.valentin@ml-pa.com>
 *
 * @}
 */

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "auto_init.h"
#include "auto_init_utils.h"
#include "auto_init_priorities.h"

#include "periph/rtc.h"
#include "rtc_utils.h"
#include "walltime.h"
#include "ztimer.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#ifndef AUTO_INIT_PRIO_MOD_WALLTIME
#  define AUTO_INIT_PRIO_MOD_WALLTIME  AUTO_INIT_PRIO_WDT_EVENT
#endif

static uint32_t _boottime;
#ifdef BACKUP_RAM
static uint32_t _boottime_bkup BACKUP_RAM;
#endif

static void *subscriber;

void walltime_change_subscribe(walltime_change_sub_t *sub)
{
    assert(sub->cb);
    sub->next = NULL;

    void **tail = &subscriber;
    while (*tail) {
        tail = &((walltime_change_sub_t *)*tail)->next;
    }
    *tail = sub;
}

bool walltime_change_unsubscribe(walltime_change_sub_t *sub)
{
    void **tail = &subscriber;
    void **prev = tail;
    while (*tail) {
        if (*tail == sub) {
            *prev = sub->next;
            return true;
        }
        prev = tail;
        tail = &((walltime_change_sub_t *)*tail)->next;
    }

    return false;
}

uint32_t walltime_get_riot(uint16_t *ms)
{
    struct tm now;
    int res = walltime_get(&now, ms);
    if (res < 0) {
        /* Store the negative ERRNO in the unsigned ms param, an ERRNO range of
         * [-32768, -1] (int16_t) (which equals [32768,65535] in uint16_t) is
         * allowed, which covers most ERRNOs. Out Of Range defaults to -1. */
        if (ms != NULL) {
            *ms = res < INT16_MIN ? UINT16_MAX : (uint16_t)res;
        }
        return 0;
    }
    return rtc_mktime(&now);
}

time_t walltime_get_unix(uint16_t *ms)
{
    struct tm now;
    int res = walltime_get(&now, ms);
    if (res < 0) {
        /* Store the negative ERRNO in the unsigned ms param, an ERRNO range of
         * [-32768, -1] (int16_t) (which equals [32768,65535] in uint16_t) is
         * allowed, which covers most ERRNOs. Out Of Range defaults to -1. */
        if (ms != NULL) {
            *ms = res < INT16_MIN ? UINT16_MAX : (uint16_t)res;
        }
        return 0;
    }
    return mktime(&now);
}

int walltime_set(struct tm *time)
{
    uint32_t now = rtc_mktime(time);
    uint32_t old = walltime_get_riot(NULL);
    int32_t diff = now - old;

    if (now > old && diff <= 0) {
        DEBUG("walltime_set: overflow\n");
        return -ERANGE;
    }
    if (now < old && diff >= 0) {
        DEBUG("walltime_set: underflow\n");
        return -ERANGE;
    }

    _boottime += diff;
#ifdef BACKUP_RAM
    _boottime_bkup += diff;
#endif

    int res = walltime_impl_set(time);

    walltime_change_sub_t *tail = subscriber;
    while (tail) {
        tail->cb(tail->ctx, diff, 0);
        tail = tail->next;
    }

    return res;
}

int walltime_get(struct tm *time, uint16_t *ms)
{
    uint16_t msec = 0;
    int res = walltime_impl_get(time, &msec);
    if (ms) {
        *ms = msec;
    }

    return res;
}

int walltime_set_alarm(struct tm *time, walltime_alarm_cb_t cb, void *arg)
{
    rtc_tm_normalize(time);
    return walltime_impl_alarm_set(time, cb, arg);
}

int walltime_get_alarm(struct tm *time)
{
    return walltime_impl_alarm_get(time);
}

uint32_t walltime_uptime(bool full)
{
    uint32_t now = walltime_get_riot(NULL);
#ifdef BACKUP_RAM
    if (full) {
        return now - _boottime_bkup;
    }
#else
    (void)full;
#endif
    return now - _boottime;
}

static void auto_init_uptime(void)
{
    walltime_impl_init();

    /* don't allow time < RIOT_EPOCH */
    struct tm now;
    walltime_get(&now, NULL);
    if (now.tm_year < RIOT_EPOCH - 1900) {
        memset(&now, 0, sizeof(now));
        now.tm_mday = 1;
        now.tm_year = RIOT_EPOCH - 1900;
        walltime_impl_set(&now);
    }

    _boottime = rtc_mktime(&now);

#ifdef BACKUP_RAM
    if (!cpu_woke_from_backup()) {
        _boottime_bkup = _boottime;
    }
#endif
}
AUTO_INIT(auto_init_uptime, AUTO_INIT_PRIO_MOD_WALLTIME);
