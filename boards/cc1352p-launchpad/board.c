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

/*
 * With the 20 dBm PA in the sub-GHz band the RF Core moves the switch itself,
 * as the antenna switching callback TI generates for this LaunchPad does
 * (SimpleLink CC13xx/CC26xx SDK 8.33.00.16, `source/ti/drivers/.meta/rf/
 * RF.Board.c.xdt`): RFC_GPO3 drives DIO29 and RFC_GPO0 (LNA enable) drives
 * DIO30, and DIO28 stays low. RFC_GPO3 is used instead of RFC_GPO1 (PA
 * enable) because, in TI's words, the latter "is sometimes not de-asserted on
 * CC1352 Rev A".
 */
void board_rf_switch_subghz(bool pa20)
{
    if (pa20 && BOARD_CC1352P_LAUNCHPAD_PA20_SUBGHZ) {
        gpio_clear(BOARD_RF_SWITCH_24G);
        /* the output is enabled by the IOC port function, as for any other
         * peripheral output */
        IOC->CFG[BOARD_RF_SWITCH_PA] = IOCFG_PORTID_RFC_GPO3;
        IOC->CFG[BOARD_RF_SWITCH_SUBGHZ] = IOCFG_PORTID_RFC_GPO0;
    }
    else {
        /* GPIO outputs again, in case the RF Core had the two pins */
        gpio_init(BOARD_RF_SWITCH_PA, GPIO_OUT);
        gpio_init(BOARD_RF_SWITCH_SUBGHZ, GPIO_OUT);
        board_rf_switch_config(BOARD_RF_PATH_SUBGHZ);
    }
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
