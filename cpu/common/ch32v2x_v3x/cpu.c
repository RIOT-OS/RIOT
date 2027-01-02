/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32v2x_v3x
 * @brief           CH32V20x and CH32V30x CPU initialization
 *
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "cpu.h"
#include "kernel_init.h"
#include "periph/init.h"
#include "periph_cpu.h"

void cpu_init(void)
{
    ch32v2x_v3x_clock_init();
    riscv_init();
    early_init();
    periph_init();
}
