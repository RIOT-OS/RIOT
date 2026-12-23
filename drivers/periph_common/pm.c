/*
 * SPDX-FileCopyrightText: 2016 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     drivers_periph_pm
 * @{
 *
 * @file
 * @brief       Platform-independent power management fallback code
 *
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 *
 * @}
 */

#include "compiler_hints.h"
#include "irq.h"
#include "periph/pm.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#ifndef PROVIDES_PM_OFF
void pm_off(void)
{
    irq_disable();
    loop_forever();
}
#endif

#ifndef PROVIDES_PM_SET_LOWEST
void pm_set_lowest(void)
{
    /* don't do anything here */
}
#endif
