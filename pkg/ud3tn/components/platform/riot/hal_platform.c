/* 
 * SPDX-FileCopyrightText: 2026 HAW Hamburg
 * SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0 
 *
 * Based on ud3tn's example implementation in [ud3tn]/components/platform/posix/hal_platform.c
 */

/*
 * hal_platform.c
 *
 * Description: contains the RIOT implementation of the hardware
 * abstraction layer interface for platform-specific functionality
 *
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/hal_io.h"
#include "platform/hal_platform.h"
#include "platform/hal_task.h"
#include "platform/hal_time.h"

void hal_time_init(void); /* not declared in public header */

void hal_platform_init(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    hal_io_init();
    hal_time_init(); /* required for logging */

}
