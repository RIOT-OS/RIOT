/*
 * SPDX-FileCopyrightText: 2023 Mesotic SAS
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53
 * @{
 *
 * @file
 * @brief       Implementation of the CPU initialization
 *
 * @author      Dylan Laduranty <dylan.laduranty@mesotic.com>
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include "assert.h"
#include "container.h"
#include "cpu.h"
#include "kernel_init.h"
#include "nrf_clock.h"
#ifdef MODULE_NRF53_IPC
#  include "nrf53_ipc_shm.h"
#endif
#include "periph_conf.h"
#include "periph/gpio.h"
#include "periph/init.h"
#include "stdio_base.h"
#include "board.h"

/**
 * @brief    LFCLK Clock selection configuration guard
*/
#if ((CLOCK_LFCLK != CLOCK_LFCLKSRC_SRC_LFRC) && \
     (CLOCK_LFCLK != CLOCK_LFCLKSRC_SRC_LFXO) && \
     (CLOCK_LFCLK != CLOCK_LFCLKSRC_SRC_LFSYNT))
#  error "LFCLK init: CLOCK_LFCLK has invalid value"
#endif

#ifdef MODULE_NRF53_NETCORE
/* hand a pin over to the network core */
static void _pin_to_netcore(gpio_t pin)
{
    NRF_GPIO_Type *port = (pin >> 5) ? NRF_P1_S : NRF_P0_S;
    unsigned num = pin & 0x1f;

    port->PIN_CNF[num] = (port->PIN_CNF[num] & ~GPIO_PIN_CNF_MCUSEL_Msk) |
                         (GPIO_PIN_CNF_MCUSEL_NetworkMCU << GPIO_PIN_CNF_MCUSEL_Pos);
}

/* let the network core run, with the pins the board gives it */
static void _netcore_start(void)
{
#  ifdef NRF53_NETCORE_PINS
    static const gpio_t pins[] = NRF53_NETCORE_PINS;

    for (unsigned i = 0; i < ARRAY_SIZE(pins); i++) {
        _pin_to_netcore(pins[i]);
    }
#  endif
    /* the bus accesses of the network core are secure, like RIOT: it reaches
     * the RAM of the application core, for the IPC */
    NRF_SPU_S->EXTDOMAIN[0].PERM = SPU_EXTDOMAIN_PERM_SECATTR_Secure
                                   << SPU_EXTDOMAIN_PERM_SECATTR_Pos;
    /* restart the network core: it may run since a previous start of this
     * core, and it begins again with the messages of this start */
    NRF_RESET_S->NETWORK.FORCEOFF = RESET_NETWORK_FORCEOFF_FORCEOFF_Hold;
#  ifdef MODULE_NRF53_IPC
    nrf53_ipc_shm_init();
#  endif
    NRF_RESET_S->NETWORK.FORCEOFF = RESET_NETWORK_FORCEOFF_FORCEOFF_Release;
}
#endif

#if defined(CPU_MODEL_NRF5340_NET)
/**
 * @brief   Initialize the CPU of the network core, set IRQ priorities
 *
 * The network core runs at 64 MHz, the application core starts it and gives
 * it its pins.
 */
void cpu_init(void)
{
    /* keep the debugger access open, unless the UICR closes it: the access
     * port is closed at each reset, a debugger finding it closed erases the
     * flash of both cores */
    NRF_CTRLAP_NS->APPROTECT.DISABLE = NRF_UICR_NS->APPROTECT;

    static_assert(CLOCK_CORECLOCK == MHZ(64),
                  "CLOCK_CORECLOCK must be 64 MHz on the network core");
    NRF_CLOCK_NS->HFCLKSRC = CLOCK_HFCLK;
    NRF_CLOCK_NS->TASKS_HFCLKSTART = 1;

    /* enable the instruction cache */
    NRF_NVMC_NS->ICACHECNF = NVMC_ICACHECNF_CACHEEN_Msk;

    /* call cortexm default initialization */
    cortexm_init();

    /* initialize stdio prior to periph_init() to allow use of DEBUG() there */
    early_init();

    /* trigger static peripheral initialization */
    periph_init();
}
#else
/**
 * @brief   Initialize the CPU, set IRQ priorities
 */
void cpu_init(void)
{
    /* keep the debugger access open, unless the UICR closes it: the access
     * port is closed at each reset, a debugger finding it closed erases the
     * flash of both cores */
    NRF_CTRLAP_S->APPROTECT.DISABLE = NRF_UICR_S->APPROTECT;
    NRF_CTRLAP_S->SECUREAPPROTECT.DISABLE = NRF_UICR_S->SECUREAPPROTECT;

    /* initialize hf clock */
static_assert((CLOCK_CORECLOCK == MHZ(128)) || CLOCK_CORECLOCK == MHZ(64),
              "CLOCK_CORECLOCK must be 64 MHz or 128 MHz");
#  if (CLOCK_CORECLOCK == MHZ(128))
    NRF_CLOCK_S->HFCLKCTRL = CLOCK_HFCLKCTRL_HCLK_Div1;
#  else
    NRF_CLOCK_S->HFCLKCTRL = CLOCK_HFCLKCTRL_HCLK_Div2;
#  endif
    /* Selects external 32MHz oscillator as clock source*/
#  if (CLOCK_HFCLK == CLOCK_HFCLKSRC_SRC_HFINT)
    NRF_CLOCK_S->HFCLKSRC = CLOCK_HFCLKSRC_SRC_HFINT;
#  else
    NRF_CLOCK_S->HFCLKSRC = CLOCK_HFCLKSRC_SRC_HFXO;
#  endif
    NRF_CLOCK_S->TASKS_HFCLKSTART = 1;

    /* Enable instruction cache */
    NRF_CACHE_S->ENABLE = CACHE_ENABLE_ENABLE_Enabled;

#  if (defined(MODULE_PERIPH_RTT) || defined(MODULE_NRF53_NETCORE)) && \
    (CLOCK_LFCLK == CLOCK_LFCLKSRC_SRC_LFXO)
    /* Enable P0.00 and P0.01 as XL1/XL2 if LXFO is selected, the network
     * core uses it too */
    NRF_P0_S->PIN_CNF[0] &= ~GPIO_PIN_CNF_MCUSEL_Msk;
    NRF_P0_S->PIN_CNF[0] |= GPIO_PIN_CNF_MCUSEL_Peripheral << GPIO_PIN_CNF_MCUSEL_Pos;
    NRF_P0_S->PIN_CNF[1] &= ~GPIO_PIN_CNF_MCUSEL_Msk;
    NRF_P0_S->PIN_CNF[1] |= GPIO_PIN_CNF_MCUSEL_Peripheral << GPIO_PIN_CNF_MCUSEL_Pos;
#  endif

#  ifdef MODULE_NRF53_NETCORE
    _netcore_start();
#  else
    /* the network core is not used: keep it off */
    NRF_RESET_S->NETWORK.FORCEOFF = RESET_NETWORK_FORCEOFF_FORCEOFF_Hold;
#  endif

    /* call cortexm default initialization */
    cortexm_init();

    /* initialize stdio prior to periph_init() to allow use of DEBUG() there */
    early_init();

    /* trigger static peripheral initialization */
    periph_init();
}
#endif
