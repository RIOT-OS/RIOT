/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32fv2x_v3x
 * @ingroup         drivers_periph_timer
 * @brief           CH32V20x and CH32V30x general-purpose timers
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <assert.h>

#include "irq.h"
#include "periph/timer.h"
#include "pfic.h"

static timer_isr_ctx_t _ctx[TIMER_NUMOF];

static bool _clock_enabled(const timer_conf_t *conf)
{
    uint32_t clocks = (conf->bus == APB1) ? RCC->APB1PCENR : RCC->APB2PCENR;
    return (clocks & conf->rcc_mask) != 0;
}

/* Accessing a stopped timer requires its bus clock, but not a running counter.
 * The caller holds the IRQ lock and restores the clock gate afterwards. */
static bool _ungate(const timer_conf_t *conf)
{
    if (_clock_enabled(conf)) {
        return false;
    }
    periph_clk_en(conf->bus, conf->rcc_mask);
    return true;
}

static void _isr(unsigned irq)
{
    for (tim_t tim = 0; tim < TIMER_NUMOF; ++tim) {
        if (timer_config[tim].irqn != irq) {
            continue;
        }

        TIM_TypeDef *dev = timer_config[tim].dev;
        /* CCxIF and CCxIE occupy the same bit positions. Disarm all matches
         * before calling user code, which may immediately rearm a channel. */
        uint16_t pending = dev->INTFR & dev->DMAINTENR &
                           (TIM_CC1IF | TIM_CC2IF | TIM_CC3IF | TIM_CC4IF);
        dev->DMAINTENR &= ~pending;
        dev->INTFR = (uint16_t)~pending;
        for (unsigned ch = 0; ch < TIMER_CHANNEL_NUMOF; ++ch) {
            if ((pending & (TIM_CC1IF << ch)) && _ctx[tim].cb) {
                _ctx[tim].cb(_ctx[tim].arg, ch);
            }
        }
        return;
    }
}

int timer_init(tim_t tim, uint32_t freq, timer_cb_t cb, void *arg)
{
    if (tim >= TIMER_NUMOF || !freq) {
        return -1;
    }
    const timer_conf_t *conf = &timer_config[tim];
    /* Timers receive twice PCLK when their APB prescaler is not unity. */
    uint32_t clk = periph_apb_clk(conf->bus);
    if (clk != CLOCK_AHB) {
        clk *= 2;
    }
    if (clk % freq) {
        return -1;
    }
    uint32_t divider = clk / freq;
    if (divider > UINT16_MAX + 1U) {
        return -1;
    }

    TIM_TypeDef *dev = conf->dev;
    unsigned state = irq_disable();
    pfic_disable_interrupt(conf->irqn);
    periph_clk_en(conf->bus, conf->rcc_mask);
    /* Reset to up-counting, internal clock, frozen output compare and no
     * pin outputs, even if a bootloader previously used the timer for PWM. */
    volatile uint32_t *reset = (conf->bus == APB1) ? &RCC->APB1PRSTR : &RCC->APB2PRSTR;
    *reset |= conf->rcc_mask;
    *reset &= ~conf->rcc_mask;
    dev->PSC = divider - 1;
#if defined(CH32V20x_D8) || defined(CH32V20x_D8W)
    /* TIM5 has a 32-bit reload register here. Clear the upper half too so
     * that the counter wraps at the same 16-bit boundary as the compares. */
    if (dev == TIM5) {
        dev->ATRLR_R32 = UINT16_MAX;
    }
    else
#endif
    {
        dev->ATRLR = UINT16_MAX;
    }
    dev->SWEVGR = TIM_UG;       /* Load the prescaler and reset the counter. */
    dev->INTFR = 0;

    _ctx[tim].cb = cb;
    _ctx[tim].arg = arg;
    pfic_set_handler(conf->irqn, _isr);
    pfic_clear_pending(conf->irqn);
    pfic_enable_interrupt(conf->irqn, 0);
    dev->CTLR1 = TIM_CEN;
    irq_restore(state);
    return 0;
}

static int _set(tim_t tim, int channel, uint16_t value, bool relative)
{
    if (tim >= TIMER_NUMOF || (unsigned)channel >= TIMER_CHANNEL_NUMOF) {
        return -1;
    }

    const timer_conf_t *conf = &timer_config[tim];
    TIM_TypeDef *dev = conf->dev;
    unsigned state = irq_disable();
    bool stopped = _ungate(conf);
    uint16_t start = dev->CNT;
    uint16_t target = relative ? start + value : value;
    uint16_t delay = target - start;

    switch (channel) {
        case 0: dev->CH1CVR = target; break;
        case 1: dev->CH2CVR = target; break;
        case 2: dev->CH3CVR = target; break;
        case 3: dev->CH4CVR = target; break;
    }

    /* Write zero only to this channel's flag, preserving concurrent matches. */
    dev->INTFR = (uint16_t)~(TIM_CC1IF << channel);
    dev->DMAINTENR |= TIM_CC1IE << channel;
    /* If the counter reached the target during programming, force the event
     * rather than waiting another full wrap. Arithmetic is modulo 2^16. */
    if (delay && (uint16_t)(dev->CNT - start) >= delay) {
        dev->SWEVGR = TIM_CC1G << channel;
    }
    if (stopped) {
        periph_clk_dis(conf->bus, conf->rcc_mask);
    }
    irq_restore(state);
    return 0;
}

int timer_set(tim_t tim, int channel, unsigned int timeout)
{
    if (timeout > UINT16_MAX) {
        return -1;
    }
    return _set(tim, channel, timeout ? timeout : 1, true);
}

int timer_set_absolute(tim_t tim, int channel, unsigned int value)
{
    return _set(tim, channel, (uint16_t)value, false);
}

int timer_clear(tim_t tim, int channel)
{
    if (tim >= TIMER_NUMOF || (unsigned)channel >= TIMER_CHANNEL_NUMOF) {
        return -1;
    }
    const timer_conf_t *conf = &timer_config[tim];
    unsigned state = irq_disable();
    bool stopped = _ungate(conf);
    conf->dev->DMAINTENR &= ~(TIM_CC1IE << channel);
    conf->dev->INTFR = (uint16_t)~(TIM_CC1IF << channel);
    if (stopped) {
        periph_clk_dis(conf->bus, conf->rcc_mask);
    }
    irq_restore(state);
    return 0;
}

unsigned int timer_read(tim_t tim)
{
    assert(tim < TIMER_NUMOF);
    const timer_conf_t *conf = &timer_config[tim];
    unsigned state = irq_disable();
    bool stopped = _ungate(conf);
    uint16_t count = conf->dev->CNT;
    if (stopped) {
        periph_clk_dis(conf->bus, conf->rcc_mask);
    }
    irq_restore(state);
    return count;
}

void timer_start(tim_t tim)
{
    assert(tim < TIMER_NUMOF);
    const timer_conf_t *conf = &timer_config[tim];
    unsigned state = irq_disable();
    periph_clk_en(conf->bus, conf->rcc_mask);
    conf->dev->CTLR1 |= TIM_CEN;
    pfic_enable_interrupt(conf->irqn, 0);
    irq_restore(state);
}

void timer_stop(tim_t tim)
{
    assert(tim < TIMER_NUMOF);
    const timer_conf_t *conf = &timer_config[tim];
    unsigned state = irq_disable();
    pfic_disable_interrupt(conf->irqn);
    if (_clock_enabled(conf)) {
        conf->dev->CTLR1 &= ~TIM_CEN;
        periph_clk_dis(conf->bus, conf->rcc_mask);
    }
    irq_restore(state);
}
