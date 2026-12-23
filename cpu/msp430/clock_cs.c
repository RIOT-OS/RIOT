/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @{
 * @file
 * @brief       MSP430 FR5xx/FR6xx Clock System (CS) initialization
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <stdbool.h>
#include <stdint.h>

#include "compiler_hints.h"
#include "macros/units.h"
#include "periph_conf.h"

/**
 * @brief   Nominal frequency of the internal very-low-power oscillator
 */
#define VLOCLK_FREQ         9400U
/**
 * @brief   Nominal frequency of the internal module oscillator
 */
#define MODCLK_FREQ         MHZ(5)
/**
 * @brief   Nominal frequency of MODCLK divided by 128
 */
#define LFMODCLK_FREQ       (MODCLK_FREQ / 128)
/**
 * @brief   Highest main clock frequency at which no FRAM wait states are needed
 */
#define FRAM_MAX_FREQ_NO_WAIT MHZ(8)

/* Returns the CSCTL1 value matching the given DCO frequency, or UINT16_MAX
 * if the frequency is not one of the factory trimmed ones */
static inline uint16_t dco_csctl1(uint32_t freq)
{
    switch (freq) {
    case MSP430_DCO_FREQ_1MHZ:      return DCOFSEL_0;
    case MSP430_DCO_FREQ_2_67MHZ:   return DCOFSEL_1;
    case MSP430_DCO_FREQ_3_33MHZ:   return DCOFSEL_2;
    case MSP430_DCO_FREQ_4MHZ:      return DCOFSEL_3;
    case MSP430_DCO_FREQ_5_33MHZ:   return DCOFSEL_4;
    case MSP430_DCO_FREQ_6_67MHZ:   return DCOFSEL_5;
    case MSP430_DCO_FREQ_8MHZ:      return DCOFSEL_6;
    case MSP430_DCO_FREQ_16MHZ:     return DCORSEL | DCOFSEL_4;
    case MSP430_DCO_FREQ_21MHZ:     return DCORSEL | DCOFSEL_5;
    case MSP430_DCO_FREQ_24MHZ:     return DCORSEL | DCOFSEL_6;
    default:                        return UINT16_MAX;
    }
}

static inline uint32_t lfxt_or_vlo_freq(void)
{
    /* When LFXT is selected but not available, the CS falls back to VLO */
    return (clock_params.lfxt_frequency) ? clock_params.lfxt_frequency
                                         : VLOCLK_FREQ;
}

/* C doesn't have constexpr() or an equivalent feature to perform complex
 * compile time tests. To still do so, we rely on constant folding and dead
 * code elimination: If a test doesn't pass, we call an undefined function with
 * a meaningful name as "error message". If that call is optimized out
 * (because the configuration test passes), the linking step passes. */
static void check_config(void)
{
    if (dco_csctl1(clock_params.target_dco_frequency) == UINT16_MAX) {
        extern void target_dco_frequency_not_supported_by_hardware(void);
        target_dco_frequency_not_supported_by_hardware();
    }

    if ((clock_params.lfxt_frequency != 0)
        && (clock_params.lfxt_frequency != 32768)) {
        extern void lfxt_frequency_must_be_0_or_32768(void);
        lfxt_frequency_must_be_0_or_32768();
    }
}

void default_clock_init(void)
{
    /* This function contains only dead code and the call should be fully
     * optimized out by the compiler. In fact, we rely on this: If it is
     * not fully optimized out, we will get linker errors. */
    check_config();

    /* Stopping watchdog timer, clock initialization may take a while. */
    WDTCTL = WDTPW | WDTHOLD;

    /* The FRAM can only be accessed without wait states up to 8 MHz. Add
     * wait states prior to increasing the clock */
    if (msp430_main_clock_freq() > FRAM_MAX_FREQ_NO_WAIT) {
        FRCTL0 = FRCTLPW | NWAITS_1;
    }

    /* unlock CS registers */
    CSCTL0_H = CSKEY_H;

    /* Workaround for erratum CS12: Changing the DCO frequency while the
     * clock dividers are set to 1 may result in clock glitches. Hence,
     * temporarily divide all clocks by 4 while changing the DCO frequency
     * and wait for the DCO to settle before applying the dividers. */
    CSCTL3 = DIVA__4 | DIVS__4 | DIVM__4;
    CSCTL1 = dco_csctl1(clock_params.target_dco_frequency);
    __delay_cycles(60);

    if (clock_params.lfxt_frequency) {
#ifdef __MSP430_HAS_PORTJ_R__
        /* The LFXT crystal is connected to PJ.4 (LFXIN) and PJ.5 (LFXOUT) */
        PJSEL0 |= BIT4 | BIT5;
        PJSEL1 &= ~(BIT4 | BIT5);
#endif
        /* enable LFXT */
        CSCTL4 &= ~LFXTOFF;
        /* Wait for the crystal to stabilize. The oscillator fault flag is set
         * by hardware as long as the crystal is not stable. */
        do {
            CSCTL5 &= ~LFXTOFFG;
            SFRIFG1 &= ~OFIFG;
        } while (SFRIFG1 & OFIFG);
    }

    /* apply the clock sources */
    CSCTL2 = clock_params.auxiliary_clock_source
             | clock_params.submain_clock_source
             | clock_params.main_clock_source;

    /* apply the clock dividers */
    CSCTL3 = (clock_params.auxiliary_clock_divider << 8)
             | (clock_params.submain_clock_divider << 4)
             | (clock_params.main_clock_divider << 0);

    /* lock CS registers */
    CSCTL0_H = 0;
}

__attribute__((weak, alias("default_clock_init"))) void clock_init(void);

static uint32_t PURE source_freq(uint16_t sel)
{
    /* the encoding of the clock sources is identical for SELM, SELS, and
     * SELA */
    switch (sel) {
    case SELM__LFXTCLK:
        return lfxt_or_vlo_freq();
    case SELM__VLOCLK:
        return VLOCLK_FREQ;
    case SELM__LFMODCLK:
        return LFMODCLK_FREQ;
    case SELM__DCOCLK:
        return clock_params.target_dco_frequency;
    case SELM__MODCLK:
    default:
        return MODCLK_FREQ;
    }
}

uint32_t PURE msp430_main_clock_freq(void)
{
    return source_freq(clock_params.main_clock_source)
           >> clock_params.main_clock_divider;
}

uint32_t PURE msp430_submain_clock_freq(void)
{
    return source_freq(clock_params.submain_clock_source >> 4)
           >> clock_params.submain_clock_divider;
}

uint32_t PURE msp430_auxiliary_clock_freq(void)
{
    return source_freq(clock_params.auxiliary_clock_source >> 8)
           >> clock_params.auxiliary_clock_divider;
}
