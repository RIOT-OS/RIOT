/*
 * SPDX-FileCopyrightText: 2026 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     boards_cc1352p_launchpad
 * @{
 *
 * @file
 * @brief       Board specific implementations for the TI CC1352P LaunchPad
 *
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include "board.h"

#include "periph/gpio.h"

void board_rf_switch_config(board_rf_path_t path)
{
    gpio_write(BOARD_RF_SWITCH_24G, path == BOARD_RF_PATH_24GHZ);
    gpio_write(BOARD_RF_SWITCH_PA, path == BOARD_RF_PATH_PA20);
    gpio_write(BOARD_RF_SWITCH_SUBGHZ, path == BOARD_RF_PATH_SUBGHZ);
}

void board_init(void)
{
    /* initialize the on-board RF switch */
    gpio_init(BOARD_RF_SWITCH_24G, GPIO_OUT);
    gpio_init(BOARD_RF_SWITCH_PA, GPIO_OUT);
    gpio_init(BOARD_RF_SWITCH_SUBGHZ, GPIO_OUT);

    /* set the default RF path */
    board_rf_switch_config(BOARD_RF_PATH_DEFAULT);
}
