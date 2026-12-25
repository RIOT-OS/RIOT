/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     examples
 * @{
 *
 * @file
 * @brief       The NimBLE controller on the network core of the nRF5340
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <stdio.h>

int main(void)
{
    /* the auto-init of NimBLE starts the controller */
    puts("NimBLE controller, the host is on the application core");
    return 0;
}
