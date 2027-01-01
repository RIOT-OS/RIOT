/*
 * SPDX-FileCopyrightText: 2016 Leon George
 * SPDX-FileCopyrightText: 2017 HAW Hamburg
 * SPDX-FileCopyrightText: 2026 Luis A. Ruiz
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_cc26xx_cc13xx
 * @ingroup     drivers_periph_timer
 * @{
 *
 * @file
 * @brief       Low-level timer driver implementation
 *
 * There are two kinds of timers. The general purpose timers (GPT) run from the
 * 48 MHz clock and are off in standby. The RTC of the always-on domain
 * (AON_RTC) runs from the 32 kHz clock, also in standby.
 *
 * The compare registers of the RTC hold 16 bits of seconds and 16 bits of
 * fraction. The counter moves 32768 times per second, so the lowest bit is not
 * used.
 *
 * A write to the AON_RTC takes up to two clocks of its domain to get there,
 * 1 us on the cc26x2/cc13x2 but 61 us on the cc26x0/cc13x0. The CPU goes on
 * meanwhile (SWCU185G section 16.3.1, SWCU117I section 14.3.1) and the driver
 * never waits for it, the interrupt checks the time of the channel instead.
 *
 * The RTC is shared. The radio needs a bit of CTL (RTC_UPD_EN) and channel 2
 * is left for the sensor controller, so this driver only changes its own bits
 * of CTL and CHCTL, always atomically, and never sets the counter.
 *
 * @author      Leon M. George <leon@georgemail.eu>
 * @author      Sebastian Meiling <s@mlng.net>
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 * @}
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "assert.h"
#include "atomic_utils.h"
#include "board.h"
#include "cpu.h"
#include "irq.h"
#include "periph_conf.h"
#include "periph/timer.h"

#include "cc26xx_cc13xx_power.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#define LOAD_VALUE              (0xffff)

#define TIMER_A_IRQ_MASK        (0x000000ff)
#define TIMER_B_IRQ_MASK        (0x0000ff00)

#define TIMER_IRQ_PRIO          (1U)

/**
 * @name    Shifts between the counter and the registers of the RTC
 *
 * The timer has 16 bits of seconds and 15 bits of fraction.
 * @{
 */
#define RTC_SEC_SHIFT           (15U)   /**< seconds go above the fraction */
#define RTC_SUBSEC_SHIFT        (17U)   /**< SUBSEC has 32 bits of fraction */
#define RTC_CMP_SHIFT           (1U)    /**< CHxCMP has 16 bits of fraction */
/** @} */

/**
 * @brief   Bit of a channel of the RTC, the same one in EVFLAGS and in CHCTL
 */
#define RTC_CHN(x)              (AON_RTC_EVFLAGS_CH0 << (8U * (x)))

/**
 * @brief   Nearest value that can be set, in ticks from now
 *
 * The event of a nearer one can be lost on the cc26x0/cc13x0 (SWCU117I section
 * 14.2.3.1). On the cc26x2/cc13x2 the event of a value that has just passed
 * comes at once (SWCU185G section 16.4.1.2).
 */
#ifdef CPU_VARIANT_X0
#  define RTC_MIN_OFFSET        (4U)
#else
#  define RTC_MIN_OFFSET        (0U)
#endif

/**
 * @brief   A value up to this many ticks in the past is due at once
 */
#define RTC_PAST_MAX            (TIMER_RTC_FREQ)

#ifdef TIMER_RTC
/* the number of a timer is also the number of its GPT */
static_assert(TIMER_RTC == (TIMER_NUMOF - 1), "the RTC must be the last timer");
#endif

typedef struct {
    uint16_t mask;
    uint16_t flag;
} _isr_cfg_t;

static _isr_cfg_t chn_isr_cfg[] = {
    { .mask = TIMER_A_IRQ_MASK, .flag = GPT_IMR_TAMIM },
    { .mask = TIMER_B_IRQ_MASK, .flag = GPT_IMR_TBMIM }
};

/**
 * @name function prototypes
 * @{
 */
static void irq_handler(tim_t tim, int channel);
static inline bool _is_rtc(tim_t tim);
static int _rtc_init(tim_t tim, uint32_t freq, timer_cb_t cb, void *arg);
static uint32_t _rtc_read(void);
static void _rtc_set_absolute(int channel, uint32_t value);
static void _rtc_clear(int channel);
/** @} */

/**
 * @brief   Allocate memory for timer interrupt context(s)
 */
static timer_isr_ctx_t isr_ctx[TIMER_NUMOF];

/**
 * @brief   State of the channels of the RTC
 */
static struct {
    uint32_t start;     /**< counter when the channel was set */
    uint32_t wait;      /**< ticks from there until it is due */
} rtc_chn[TIMER_CHANNEL_NUMOF];

/**
 * @brief   Check if a timer is the RTC
 *
 * Without `TIMER_RTC` in the board, the compiler drops the code for the RTC.
 *
 * @param[in] tim   index of the timer
 *
 * @return          true if the timer is the RTC
 */
static inline bool _is_rtc(tim_t tim)
{
#ifdef TIMER_RTC
    return tim == TIMER_RTC;
#else
    (void)tim;
    return false;
#endif
}

/**
 * @brief   Enable global interrupts for timer channel(s)
 *
 * @param[in] tim   index of the timer
 */
static void _irq_enable(tim_t tim)
{
    assert(tim < TIMER_NUMOF);

    /* enable global timer interrupt for channel A */
    IRQn_Type irqn = GPTIMER_0A_IRQN + (2 * tim);
    NVIC_SetPriority(irqn, TIMER_IRQ_PRIO);
    NVIC_EnableIRQ(irqn);
    /* and channel B, if enabled */
    if(timer_config[tim].chn == 2) {
        irqn++;
        NVIC_SetPriority(irqn, TIMER_IRQ_PRIO);
        NVIC_EnableIRQ(irqn);
    }
}

/**
 * @brief   Get the GPT register base for a timer
 *
 * @param[in] tim   index of the timer
 *
 * @return          base address
 */
static inline gpt_reg_t *dev(tim_t tim)
{
    assert(tim < TIMER_NUMOF);

    return ((gpt_reg_t *)(GPT0_BASE | (((uint32_t)tim) << 12)));
}

/**
 * @brief   Initialize the RTC, without setting its counter
 *
 * @param[in] tim   index of the timer
 * @param[in] freq  frequency, only @ref TIMER_RTC_FREQ
 * @param[in] cb    callback of the channels
 * @param[in] arg   argument of the callback
 *
 * @retval  0       success
 * @retval  -1      the RTC does not have this frequency
 */
static int _rtc_init(tim_t tim, uint32_t freq, timer_cb_t cb, void *arg)
{
    assert(timer_config[tim].cfg == TIMER_CFG_RTC);

    if (freq != TIMER_RTC_FREQ) {
        DEBUG("timer_init: the RTC only runs at 32768 Hz!\n");
        return -1;
    }

    uint32_t ctl = AON_RTC_CTL_EN;
    uint32_t chn = 0;

    for (unsigned i = 0; i < timer_config[tim].chn; i++) {
        ctl |= AON_RTC_CTL_COMB_EV_MASK_CH0 << i;
        chn |= RTC_CHN(i);
    }

    atomic_fetch_and_u32(&AON_RTC->CHCTL, ~chn);
    AON_RTC->EVFLAGS = chn;

    isr_ctx[tim].cb = cb;
    isr_ctx[tim].arg = arg;

    atomic_fetch_or_u32(&AON_RTC->CTL, ctl);
    NVIC_EnableIRQ(AON_RTC_IRQN);

    return 0;
}

/**
 * @brief   Read the counter of the RTC
 *
 * @return          31 bits, @ref TIMER_RTC_FREQ ticks per second
 */
static uint32_t _rtc_read(void)
{
    uint32_t sec;
    uint32_t subsec;

    /* Reading the seconds latches the fraction. The RF Core reads the RTC too,
     * so the fraction may come from its read and belong to the next second. */
    do {
        sec = AON_RTC->SEC;
        subsec = AON_RTC->SUBSEC;
    } while (sec != AON_RTC->SEC);

    return ((sec << RTC_SEC_SHIFT) | (subsec >> RTC_SUBSEC_SHIFT))
           & TIMER_RTC_MAX_VALUE;
}

/**
 * @brief   Set a channel of the RTC
 *
 * @param[in] channel   channel number
 * @param[in] value     counter value at which the channel is due
 */
static void _rtc_set_absolute(int channel, uint32_t value)
{
    unsigned state = irq_disable();

    uint32_t now = _rtc_read();
    uint32_t wait = (value - now) & TIMER_RTC_MAX_VALUE;

    if ((wait <= RTC_MIN_OFFSET) ||
        (wait > (TIMER_RTC_MAX_VALUE - RTC_PAST_MAX))) {
        wait = RTC_MIN_OFFSET;
    }

    rtc_chn[channel].start = now;
    rtc_chn[channel].wait = wait;

    AON_RTC->EVFLAGS = RTC_CHN(channel);
    if (channel == 0) {
        AON_RTC->CH0CMP = (now + wait) << RTC_CMP_SHIFT;
    }
    else {
        AON_RTC->CH1CMP = (now + wait) << RTC_CMP_SHIFT;
    }
    AON_RTC->CHCTL |= RTC_CHN(channel);

    irq_restore(state);
}

/**
 * @brief   Disable a channel of the RTC
 *
 * @param[in] channel   channel number
 */
static void _rtc_clear(int channel)
{
    atomic_fetch_and_u32(&AON_RTC->CHCTL, ~RTC_CHN(channel));
}

uword_t timer_query_freqs_numof(tim_t dev)
{
    assert(dev < TIMER_NUMOF);
    /* 32 bit timers only work at CPU clock, the RTC at 32768 Hz */
    if ((timer_config[dev].cfg == GPT_CFG_32T) || _is_rtc(dev)) {
        return 1;
    }

    return 256;
}

uword_t timer_query_channel_numof(tim_t dev)
{
    assert(dev < TIMER_NUMOF);
    return timer_config[dev].chn;
}

uint32_t timer_query_freqs(tim_t dev, uword_t index)
{
    assert(dev < TIMER_NUMOF);

    if (_is_rtc(dev)) {
        return index ? 0 : TIMER_RTC_FREQ;
    }

    /* 32 bit timers only work at CPU clock */
    if (timer_config[dev].cfg == GPT_CFG_32T) {
        if (index) {
            return 0;
        }
        return RCOSC48M_FREQ;
    }

    if (index > UINT8_MAX) {
        return 0;
    }
    return RCOSC48M_FREQ / (index + 1);
}

int timer_init(tim_t tim, uint32_t freq, timer_cb_t cb, void *arg)
{
    DEBUG("timer_init(%u, %" PRIu32 ")\n", tim, freq);
    /* make sure given timer is valid */
    if (tim >= TIMER_NUMOF) {
        return -1;
    }

    if (_is_rtc(tim)) {
        return _rtc_init(tim, freq, cb, arg);
    }

    /* enable the timer clock */
    power_clock_enable_gpt(tim);

    /* stop the timer and disable its channels: a debugger may reset only the
     * core, and then the ones of the previous firmware are still set */
    dev(tim)->CTL = 0;
    dev(tim)->IMR = 0;

    /* save context */
    isr_ctx[tim].cb = cb;
    isr_ctx[tim].arg = arg;

    uint32_t chan_mode = (GPT_TXMR_TXMR_PERIODIC | GPT_TXMR_TXMIE);
    uint32_t prescaler = 0;
    if (timer_config[tim].cfg == GPT_CFG_32T) {
        if (timer_config[tim].chn > 1) {
            DEBUG("timer_init: in 32Bit mode single channel only!\n");
            return -1;
        }
        if (freq != RCOSC48M_FREQ) {
            DEBUG("timer_init: in 32Bit mode freq must equal system clock!\n");
            return -1;
        }
        chan_mode |= GPT_TXMR_TXCDIR_UP;
    }
    else if (timer_config[tim].cfg == GPT_CFG_16T) {
        /* prescaler only available in 16Bit mode */
        prescaler = RCOSC48M_FREQ;
        prescaler += freq / 2;
        prescaler /= freq;
        if (prescaler > 0) {
            prescaler--;
        }
        if (prescaler > 255) {
            prescaler = 255;
        }
        dev(tim)->TAILR = LOAD_VALUE;
        dev(tim)->TAPR = prescaler;
    }
    else {
        DEBUG("timer_init: invalid timer config must be 16 or 32Bit mode!\n");
        return -1;
    }
    /* configure channels and start timer */
    dev(tim)->CFG  = timer_config[tim].cfg;
    dev(tim)->CTL = GPT_CTL_TAEN;
    dev(tim)->TAMR = chan_mode;

    if (timer_config[tim].chn == 2) {
        /* set the timer speed */
        dev(tim)->TBPR = prescaler;
        dev(tim)->TBMR = chan_mode;
        dev(tim)->TBILR = LOAD_VALUE;
        dev(tim)->CTL = GPT_CTL_TAEN | GPT_CTL_TBEN;
    }
    /* enable timer IRQs */
    _irq_enable(tim);

    return 0;
}

int timer_set_absolute(tim_t tim, int channel, unsigned int value)
{
    DEBUG("timer_set_absolute(%u, %u, %u)\n", tim, channel, value);

    if ((tim >= TIMER_NUMOF) || (channel >= timer_config[tim].chn)) {
        return -1;
    }

    if (_is_rtc(tim)) {
        _rtc_set_absolute(channel, value);
        return 0;
    }

    dev(tim)->ICLR = chn_isr_cfg[channel].flag;
    if (channel == 0) {
        dev(tim)->TAMATCHR = (timer_config[tim].cfg == GPT_CFG_32T) ?
                             value : (LOAD_VALUE - value);
    }
    else {
        dev(tim)->TBMATCHR = (timer_config[tim].cfg == GPT_CFG_32T) ?
                             value : (LOAD_VALUE - value);
    }

    /* unmask IRQ */
    atomic_fetch_or_u32(&dev(tim)->IMR, chn_isr_cfg[channel].flag);

    return 0;
}

int timer_clear(tim_t tim, int channel)
{
    DEBUG("timer_clear(%u, %d)\n", tim, channel);
    if ((tim >= TIMER_NUMOF) || (channel >= timer_config[tim].chn)) {
        return -1;
    }

    if (_is_rtc(tim)) {
        _rtc_clear(channel);
        return 0;
    }

    /* clear interrupt flags */
    atomic_fetch_and_u32(&dev(tim)->IMR, ~chn_isr_cfg[channel].flag);

    return 0;
}

unsigned int timer_read(tim_t tim)
{
    DEBUG("timer_read(%u)\n", tim);
    if (tim >= TIMER_NUMOF) {
        return 0;
    }
    if (_is_rtc(tim)) {
        return _rtc_read();
    }
    if (timer_config[tim].cfg == GPT_CFG_32T) {
        return dev(tim)->TAV;
    }
    return LOAD_VALUE - (dev(tim)->TAV & 0xFFFF);
}

void timer_stop(tim_t tim)
{
    DEBUG("timer_stop(%u)\n", tim);
    if (tim < TIMER_NUMOF) {
        if (_is_rtc(tim)) {
            /* no other driver uses the counter, so it can stop */
            atomic_fetch_and_u32(&AON_RTC->CTL, ~AON_RTC_CTL_EN);
            return;
        }
        dev(tim)->CTL = 0;
    }
}

void timer_start(tim_t tim)
{
    DEBUG("timer_start(%u)\n", tim);

    if (tim < TIMER_NUMOF) {
        if (_is_rtc(tim)) {
            atomic_fetch_or_u32(&AON_RTC->CTL, AON_RTC_CTL_EN);
        }
        else if (timer_config[tim].chn == 1) {
            dev(tim)->CTL = GPT_CTL_TAEN;
        }
        else if (timer_config[tim].chn == 2) {
            dev(tim)->CTL = GPT_CTL_TAEN | GPT_CTL_TBEN;
        }
    }
}

/**
 * @brief   Timer interrupt handler
 *
 * @param[in] tim       index of the timer
 * @param[in] channel   channel number (0=A, 1=B)
 */
static void irq_handler(tim_t tim, int channel)
{
    assert(tim < TIMER_NUMOF);
    assert(channel < timer_config[tim].chn);

    uint32_t mis;
    /* Latch the active interrupt flags */
    mis = dev(tim)->MIS & chn_isr_cfg[channel].mask;
    /* Clear the latched interrupt flags */
    dev(tim)->ICLR = mis;

    if (mis & chn_isr_cfg[channel].flag) {
        /* Disable further match interrupts for this timer/channel */
        atomic_fetch_and_u32(&dev(tim)->IMR, ~chn_isr_cfg[channel].flag);
        /* Invoke the callback function */
        isr_ctx[tim].cb(isr_ctx[tim].arg, channel);
    }

    cortexm_isr_end();
}

void isr_timer0_chan0(void) {irq_handler(0, 0);}
void isr_timer0_chan1(void) {irq_handler(0, 1);}
void isr_timer1_chan0(void) {irq_handler(1, 0);}
void isr_timer1_chan1(void) {irq_handler(1, 1);}
void isr_timer2_chan0(void) {irq_handler(2, 0);}
void isr_timer2_chan1(void) {irq_handler(2, 1);}
void isr_timer3_chan0(void) {irq_handler(3, 0);}
void isr_timer3_chan1(void) {irq_handler(3, 1);}

#ifdef TIMER_RTC
/**
 * @brief   Interrupt of the RTC, the same one for all its channels
 */
void isr_aon_rtc(void)
{
    for (unsigned i = 0; i < timer_config[TIMER_RTC].chn; i++) {
        if (!(AON_RTC->EVFLAGS & RTC_CHN(i))) {
            continue;
        }
        AON_RTC->EVFLAGS = RTC_CHN(i);

        /* The event can belong to an older value of the channel, so the time
         * since the current one was set decides */
        uint32_t passed = (_rtc_read() - rtc_chn[i].start)
                          & TIMER_RTC_MAX_VALUE;

        if ((AON_RTC->CHCTL & RTC_CHN(i)) && (passed >= rtc_chn[i].wait)) {
            _rtc_clear(i);
            isr_ctx[TIMER_RTC].cb(isr_ctx[TIMER_RTC].arg, i);
        }
    }

    cortexm_isr_end();
}
#endif
