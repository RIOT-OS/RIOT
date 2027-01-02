/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_ch32v30x
 * @brief           CH32V30x startup using the reset clock configuration
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "cpu.h"
#include "kernel_init.h"
#include "periph/init.h"

#define ENABLE_DEBUG 0
#include "debug.h"

extern void __libc_init_array(void);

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

void cpu_init(void)
{
    riscv_init();
    early_init();
    periph_init();
}
