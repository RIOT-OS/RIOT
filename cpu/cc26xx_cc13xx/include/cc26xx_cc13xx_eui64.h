/*
 * SPDX-FileCopyrightText: 2020 Locha Inc
 * SPDX-FileCopyrightText: 2026 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_cc26xx_cc13xx
 * @{
 *
 * @file
 * @brief       IEEE address (EUI-64) of the CC13xx/CC26xx
 *
 * @author      Jean Pierre Dudey <jeandudey@hotmail.com>
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <stdint.h>

#include "byteorder.h"
#include "cpu.h"
#include "net/eui64.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Get the IEEE address (EUI-64) of the device
 *
 * Each half is the one of the custom address of the customer configuration
 * (CCFG) if it is programmed there, and otherwise the one of the address
 * that TI programs at production. The CC13x0/CC26x0 and the CC13x2/CC26x2
 * have the same registers for it:
 *
 * - FCFG1:MAC_15_4_0 holds "the first 32-bits of the 64-bit MAC 15.4
 *   address" and MAC_15_4_1 the last ones (CC13x2, CC26x2 Technical
 *   Reference Manual, SWCU185G, 11.4.1.44 and 11.4.1.45; CC13x0, CC26x0
 *   Technical Reference Manual, SWCU117I, 9.2.1.1.47 and 9.2.1.1.48).
 * - CCFG:IEEE_MAC_0 and IEEE_MAC_1 hold bits 31:0 and 63:32 of the custom
 *   address: "If different from 0xFFFFFFFF then the value of this field is
 *   applied; otherwise use value from FCFG" (`hw_ccfg.h` of the SimpleLink
 *   CC13xx/CC26xx SDK 8.33.00.16, and SWCU117I, 9.1.1.9 and 9.1.1.10).
 *
 * Both are numbers, so the first byte in memory is the last one of the
 * EUI-64. On a LaunchPad the FCFG words read, for example, 0x1C123456 and
 * 0x00124B00 for the address 00:12:4B:00:1C:12:34:56, which starts with
 * TI's OUI 00:12:4B.
 *
 * It has the signature of an EUI-64 provider (see @ref net_eui_provider): the
 * boards use it as the provider of the sub-GHz radio of the CC13x2, so it is
 * the long address of its network interface.
 *
 * @param[in]   index   unused, the device has one address
 * @param[out]  addr    the address
 *
 * @retval  0 always
 */
static inline int cc26xx_cc13xx_get_eui64(uint8_t index, eui64_t *addr)
{
    (void)index;

    uint32_t low = CCFG->IEEE_MAC_0;
    uint32_t high = CCFG->IEEE_MAC_1;

    if (low == UINT32_MAX) {
        low = FCFG->MAC_15_4_0;
    }
    if (high == UINT32_MAX) {
        high = FCFG->MAC_15_4_1;
    }

    addr->uint64 = byteorder_htonll(((uint64_t)high << 32) | low);

    return 0;
}

#ifdef __cplusplus
}
#endif

/** @} */
