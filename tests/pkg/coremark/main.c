/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Test application for the CoreMark package
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <inttypes.h>
#include <stdio.h>

#include "clk.h"
#include "coremark_riot.h"

int main(void)
{
    puts("Starting CoreMark");
    printf("Board            : %s\n", RIOT_BOARD);
    printf("CPU              : %s\n", RIOT_CPU);
#ifndef CPU_NATIVE
    printf("Core clock (Hz)  : %" PRIu32 "\n", coreclk());
#endif

    coremark_main();

    puts("CoreMark finished");

    return 0;
}
