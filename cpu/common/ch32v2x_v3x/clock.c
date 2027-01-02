/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32fv2x_v3x
 * @brief           CH32V20x and CH32V30x peripheral clock control
 *
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <stdbool.h>

#include "panic.h"
#include "periph_conf.h"

_Static_assert(CLOCK_CORECLOCK <= MHZ(144), "Core clock exceeds 144 MHz");
_Static_assert(CLOCK_AHB == CLOCK_CORECLOCK && CLOCK_APB2 == CLOCK_AHB &&
               (CLOCK_APB1 == CLOCK_AHB || CLOCK_APB1 * 2 == CLOCK_AHB),
               "Unsupported bus clock configuration");

/* On D8/D8W the HSE divider affects the PLL, not direct SYSCLK. */
#if CONFIG_BOARD_HAS_HSE && (defined(CH32V20x_D8) || defined(CH32V20x_D8W))
#define PLL_INPUT   (CLOCK_INPUT / 4)
#define CH32V20X_USBPRE_MASK   (3U << 22)
#else
#define PLL_INPUT   CLOCK_INPUT
#endif

#define PLL_MUL     (CLOCK_CORECLOCK / PLL_INPUT)

#if PLL_INPUT == 0
#error "Clock input must be nonzero"
#elif CLOCK_CORECLOCK == CLOCK_INPUT
#define PLL_BITS    0U  /* Direct clock, PLL disabled */
#elif defined(CH32V30x_D8C) && (CLOCK_CORECLOCK * 2 == PLL_INPUT * 13)
#define PLL_BITS    RCC_PLLMULL6_5_EXTEN
#elif CLOCK_CORECLOCK % PLL_INPUT != 0
#error "Core clock cannot be generated from the selected oscillator"
#elif defined(CH32V30x_D8C) && PLL_MUL == 18
#define PLL_BITS    RCC_PLLMULL18_EXTEN
#elif defined(CH32V30x_D8C) && PLL_MUL == 16
#define PLL_BITS    RCC_PLLMULL16_EXTEN
#elif defined(CH32V30x_D8C) && PLL_MUL == 15
#define PLL_BITS    RCC_PLLMULL15_EXTEN
#elif PLL_MUL == 18
#define PLL_BITS    RCC_PLLMULL18
#elif !defined(CH32V30x_D8C) && PLL_MUL == 2
#define PLL_BITS    RCC_PLLMULL2
#elif PLL_MUL >= 3 && PLL_MUL <= 16
#define PLL_BITS    ((PLL_MUL - 2) * RCC_PLLMULL_0)
#else
#error "Unsupported PLL multiplier for this CH32V2x/V3x"
#endif

static bool _wait_for(volatile uint32_t *reg, uint32_t mask, uint32_t value)
{
    for (unsigned i = 0; i < HSE_STARTUP_TIMEOUT; ++i) {
        if ((*reg & mask) == value) {
            return true;
        }
    }
    return false;
}

static void _switch_clock(uint32_t source, uint32_t status)
{
    RCC->CFGR0 = (RCC->CFGR0 & ~RCC_SW) | source;
    if (!_wait_for(&RCC->CFGR0, RCC_SWS, status)) {
        core_panic(PANIC_GENERAL_ERROR, "SYSCLK switch failed");
    }
}

void ch32v2x_v3x_clock_init(void)
{
    /* A bootloader may have left the PLL running. Reconfigure it from HSI. */
    RCC->CTLR |= RCC_HSION;
    if (!_wait_for(&RCC->CTLR, RCC_HSIRDY, RCC_HSIRDY)) {
        core_panic(PANIC_GENERAL_ERROR, "HSI startup failed");
    }
    _switch_clock(RCC_SW_HSI, RCC_SWS_HSI);
    RCC->CTLR &= ~RCC_PLLON;
    if (!_wait_for(&RCC->CTLR, RCC_PLLRDY, 0)) {
        core_panic(PANIC_GENERAL_ERROR, "PLL shutdown failed");
    }

    bool use_hse = false;
    if (CONFIG_BOARD_HAS_HSE) {
        RCC->CTLR |= RCC_HSEON;
        use_hse = _wait_for(&RCC->CTLR, RCC_HSERDY, RCC_HSERDY);
    }
    if (!use_hse) {
        RCC->CTLR &= ~RCC_HSEON;
        /* Never run peripheral drivers at a different rate than advertised. */
        uint32_t required = (CLOCK_CORECLOCK == CLOCK_INPUT) ? CLOCK_INPUT : PLL_INPUT;
        if (required != HSI_VALUE) {
            core_panic(PANIC_GENERAL_ERROR, "HSE startup failed");
        }
    }

    uint32_t cfg = RCC->CFGR0 & ~(RCC_HPRE | RCC_PPRE1 | RCC_PPRE2 |
                                  RCC_PLLSRC | RCC_PLLXTPRE | RCC_PLLMULL);
    if (CLOCK_APB1 != CLOCK_AHB) {
        cfg |= RCC_PPRE1_DIV2;
    }
    if (CLOCK_CORECLOCK == CLOCK_INPUT) {
        RCC->CFGR0 = cfg;
        if (use_hse) {
            _switch_clock(RCC_SW_HSE, RCC_SWS_HSE);
        }
        return;
    }

    if (use_hse) {
#ifdef CH32V30x_D8C
        /* Feed HSE directly to the main PLL, bypassing PLL2. */
        RCC->CFGR2 &= ~(RCC_PREDIV1SRC | RCC_PREDIV1);
#elif defined(CH32V20X_USBPRE_MASK)
        /* A bootloader's USB /5 mode can select HSE /2 instead of HSE /4. */
        if ((cfg & CH32V20X_USBPRE_MASK) == CH32V20X_USBPRE_MASK) {
            cfg &= ~CH32V20X_USBPRE_MASK;
        }
#endif
        cfg |= RCC_PLLSRC_HSE;
    }
    else {
        /* Bypass the default HSI / 2 prescaler. */
        EXTEN->EXTEN_CTR |= EXTEN_PLL_HSI_PRE;
    }
    RCC->CFGR0 = cfg | PLL_BITS;
    RCC->CTLR |= RCC_PLLON;
    if (!_wait_for(&RCC->CTLR, RCC_PLLRDY, RCC_PLLRDY)) {
        core_panic(PANIC_GENERAL_ERROR, "PLL startup failed");
    }
    _switch_clock(RCC_SW_PLL, RCC_SWS_PLL);
}

void periph_clk_en(bus_t bus, uint32_t mask)
{
    if (bus == APB1) {
        RCC->APB1PCENR |= mask;
    }
    else {
        RCC->APB2PCENR |= mask;
    }
}

void periph_clk_dis(bus_t bus, uint32_t mask)
{
    if (bus == APB1) {
        RCC->APB1PCENR &= ~mask;
    }
    else {
        RCC->APB2PCENR &= ~mask;
    }
}

uint32_t periph_apb_clk(bus_t bus)
{
    return (bus == APB1) ? CLOCK_APB1 : CLOCK_APB2;
}
