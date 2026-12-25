/*
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_cc26xx_cc13xx
 * @ingroup     drivers_periph_rtt
 * @{
 *
 * @file
 * @brief       Low-level RTT driver implementation
 *
 * The RTT is the always-on RTC (AON_RTC). Channel 0 is used for the alarm and
 * channel 1 for the overflow.
 *
 * The compare registers hold 16 bits of seconds and 16 bits of fraction. The
 * counter moves 32768 times per second, so the lowest bit is not used.
 *
 * A write to the AON_RTC takes up to two clocks of its domain to get there,
 * 1 us on the cc26x2/cc13x2 but 61 us on the cc26x0/cc13x0. The driver does not
 * wait for it, the interrupt checks the time of the alarm instead.
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cpu.h"
#include "irq.h"
#include "periph/rtt.h"

/**
 * @name    Shifts between the counter and the registers
 *
 * The counter has 16 bits of seconds and 15 bits of fraction.
 * @{
 */
#define SEC_SHIFT       (15U)   /**< the seconds go above the fraction */
#define SUBSEC_SHIFT    (17U)   /**< SUBSEC has 32 bits of fraction */
#define CMP_SHIFT       (1U)    /**< CHxCMP has 16 bits of fraction */
/** @} */

/**
 * @brief   Time after an overflow in which channel 1 can not wait for the next
 *
 * A compare value that was passed less than one second ago causes an event at
 * once (SWCU185G section 16.4.1.8, SWCU117I section 14.4.1.8).
 */
#define OVERFLOW_GUARD  RTT_SEC_TO_TICKS(2)

/**
 * @brief   An alarm that is up to this much in the past is due at once
 */
#define ALARM_PAST_MAX  RTT_SEC_TO_TICKS(1)

static uint32_t _alarm;
static uint32_t _alarm_start;
static rtt_cb_t _alarm_cb;
static void *_alarm_arg;
static rtt_cb_t _overflow_cb;
static void *_overflow_arg;

static void _ctl_update(uint32_t clear, uint32_t set);
static bool _alarm_reached(void);

/**
 * @brief   Change bits of CTL, where RTC_UPD_EN belongs to the radio
 *
 * @param[in] clear     bits to clear
 * @param[in] set       bits to set
 */
static void _ctl_update(uint32_t clear, uint32_t set)
{
    unsigned state = irq_disable();

    AON_RTC->CTL = (AON_RTC->CTL & ~clear) | set;

    irq_restore(state);
}

void rtt_init(void)
{
    AON_RTC->CHCTL &= ~(AON_RTC_CHCTL_CH0_EN | AON_RTC_CHCTL_CH1_EN);
    AON_RTC->EVFLAGS = AON_RTC_EVFLAGS_CH0 | AON_RTC_EVFLAGS_CH1;
    _ctl_update(AON_RTC_CTL_COMB_EV_MASK_m,
                AON_RTC_CTL_COMB_EV_MASK_CH0 | AON_RTC_CTL_COMB_EV_MASK_CH1);
    NVIC_EnableIRQ(AON_RTC_IRQN);

    rtt_poweron();
}

void rtt_set_overflow_cb(rtt_cb_t cb, void *arg)
{
    assert(cb);

    unsigned state = irq_disable();

    _overflow_cb = cb;
    _overflow_arg = arg;
    AON_RTC->EVFLAGS = AON_RTC_EVFLAGS_CH1;
    AON_RTC->CH1CMP = (rtt_get_counter() < OVERFLOW_GUARD)
                    ? (OVERFLOW_GUARD << CMP_SHIFT) : 0;
    AON_RTC->CHCTL |= AON_RTC_CHCTL_CH1_EN;

    irq_restore(state);
}

void rtt_clear_overflow_cb(void)
{
    unsigned state = irq_disable();

    _overflow_cb = NULL;
    AON_RTC->CHCTL &= ~AON_RTC_CHCTL_CH1_EN;

    irq_restore(state);
}

uint32_t rtt_get_counter(void)
{
    uint32_t sec;
    uint32_t subsec;

    /* Reading the seconds latches the fraction. The RF Core reads the RTC too,
     * so the fraction may come from its read and belong to the next second. */
    do {
        sec = AON_RTC->SEC;
        subsec = AON_RTC->SUBSEC;
    } while (sec != AON_RTC->SEC);

    return ((sec << SEC_SHIFT) | (subsec >> SUBSEC_SHIFT)) & RTT_MAX_VALUE;
}

void rtt_set_alarm(uint32_t alarm, rtt_cb_t cb, void *arg)
{
    assert(cb);

    unsigned state = irq_disable();

    _alarm = alarm & RTT_MAX_VALUE;
    _alarm_start = rtt_get_counter();
    _alarm_cb = cb;
    _alarm_arg = arg;
    AON_RTC->EVFLAGS = AON_RTC_EVFLAGS_CH0;
    AON_RTC->CH0CMP = alarm << CMP_SHIFT;
    AON_RTC->CHCTL |= AON_RTC_CHCTL_CH0_EN;

    irq_restore(state);
}

uint32_t rtt_get_alarm(void)
{
    return _alarm;
}

void rtt_clear_alarm(void)
{
    unsigned state = irq_disable();

    _alarm_cb = NULL;
    AON_RTC->CHCTL &= ~AON_RTC_CHCTL_CH0_EN;

    irq_restore(state);
}

void rtt_poweron(void)
{
    _ctl_update(0, AON_RTC_CTL_EN);
}

void rtt_poweroff(void)
{
    _ctl_update(AON_RTC_CTL_EN, 0);
}

/**
 * @brief   Check if the alarm is due
 *
 * The event of an older alarm can still be read after this one was set, so the
 * time since then decides. An alarm of the last second is due at once.
 *
 * @return  true if the time of the alarm has come, false otherwise
 */
static bool _alarm_reached(void)
{
    uint32_t wait = (_alarm - _alarm_start) & RTT_MAX_VALUE;
    uint32_t passed = (rtt_get_counter() - _alarm_start) & RTT_MAX_VALUE;

    return (passed >= wait) || (wait > (RTT_MAX_VALUE - ALARM_PAST_MAX));
}

/**
 * @brief   Interrupt of the AON_RTC, for the alarm and the overflow
 */
void isr_aon_rtc(void)
{
    uint32_t events = AON_RTC->EVFLAGS;

    AON_RTC->EVFLAGS = events;

    if ((events & AON_RTC_EVFLAGS_CH0) && _alarm_cb && _alarm_reached()) {
        rtt_cb_t cb = _alarm_cb;

        rtt_clear_alarm();
        cb(_alarm_arg);
    }

    if ((events & AON_RTC_EVFLAGS_CH1) && _overflow_cb) {
        if (rtt_get_counter() < OVERFLOW_GUARD) {
            _overflow_cb(_overflow_arg);
        }
        else {
            /* the guard has passed, wait for the overflow itself */
            AON_RTC->CH1CMP = 0;
        }
    }

    cortexm_isr_end();
}
