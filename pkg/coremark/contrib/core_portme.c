/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     pkg_coremark
 * @{
 *
 * @file
 * @brief       CoreMark porting layer for RIOT
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <assert.h>
#include <stdio.h>

#include "coremark.h"
#include "core_portme.h"
#include "time_units.h"
#include "ztimer.h"

static_assert(sizeof(ee_ptr_int) == sizeof(ee_u8 *),
              "ee_ptr_int must be able to hold a pointer");
static_assert(sizeof(ee_u32) == 4, "ee_u32 must be a 32 bit unsigned type");

/* The seeds are read from volatile variables so that the compiler cannot
 * precompute the results. The values are defined by the CoreMark run rules. */
#if VALIDATION_RUN
volatile ee_s32 seed1_volatile = 0x3415;
volatile ee_s32 seed2_volatile = 0x3415;
volatile ee_s32 seed3_volatile = 0x66;
#endif
#if PERFORMANCE_RUN
volatile ee_s32 seed1_volatile = 0x0;
volatile ee_s32 seed2_volatile = 0x0;
volatile ee_s32 seed3_volatile = 0x66;
#endif
#if PROFILE_RUN
volatile ee_s32 seed1_volatile = 0x8;
volatile ee_s32 seed2_volatile = 0x8;
volatile ee_s32 seed3_volatile = 0x8;
#endif
volatile ee_s32 seed4_volatile = ITERATIONS;
volatile ee_s32 seed5_volatile = 0;

ee_u32 default_num_contexts = 1;

/* ZTIMER_USEC is used as time base, the ticks are microseconds. With a 32 bit
 * counter, runs of up to ~71 minutes can be measured. */
#define EE_TICKS_PER_SEC    (US_PER_SEC)

static CORE_TICKS _start_time_val;
static CORE_TICKS _stop_time_val;

void start_time(void)
{
    /* ztimer_acquire() called in portable_init() */
    _start_time_val = ztimer_now(ZTIMER_USEC);
}

void stop_time(void)
{
    _stop_time_val = ztimer_now(ZTIMER_USEC);
}

CORE_TICKS get_time(void)
{
    return _stop_time_val - _start_time_val;
}

secs_ret time_in_secs(CORE_TICKS ticks)
{
    return ((secs_ret)ticks) / (secs_ret)EE_TICKS_PER_SEC;
}

void portable_init(core_portable *p, int *argc, char *argv[])
{
    (void)argc;
    (void)argv;

    /* keep the timer running during the whole benchmark */
    ztimer_acquire(ZTIMER_USEC);

    p->portable_id = 1;
}

void portable_fini(core_portable *p)
{
    ztimer_release(ZTIMER_USEC);

    p->portable_id = 0;
}
