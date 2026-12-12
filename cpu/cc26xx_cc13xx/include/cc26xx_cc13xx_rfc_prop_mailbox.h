/*
 * SPDX-FileCopyrightText: 2020 Locha Inc
 * SPDX-FileCopyrightText: 2026 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_cc26xx_cc13xx
 * @{
 *
 * @file
 * @brief           CC26xx/CC13xx RF Core proprietary PHY interface definitions
 *
 * The names are those of the TRM (SWCU185G, chapter 25) with the `RFC_`
 * prefix, e.g. `PROP_DONE_OK` is #RFC_PROP_DONE_OK.
 *
 * @author          Jean Pierre Dudey <jeandudey@hotmail.com>
 * @author          Luis A. Ruiz <luisan00@hotmail.com>
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    Radio operation status
 * @{
 */
/**
 * @brief   Operation finished normally
 */
typedef enum {
    RFC_PROP_DONE_OK            = 0x3400,   /**< Operation ended normally */
    RFC_PROP_DONE_RXTIMEOUT     = 0x3401,   /**< Operation stopped after end
                                                 trigger while waiting for
                                                 sync */
    RFC_PROP_DONE_BREAK         = 0x3402,   /**< Rx stopped due to timeout in
                                                 the middle of a packet */
    RFC_PROP_DONE_ENDED         = 0x3403,   /**< Operation stopped after end
                                                 trigger during reception */
    RFC_PROP_DONE_STOPPED       = 0x3404,   /**< Operation stopped after stop
                                                 command */
    RFC_PROP_DONE_ABORT         = 0x3405,   /**< Operation aborted by abort
                                                 command */
    RFC_PROP_DONE_RXERR         = 0x3406,   /**< Operation ended after receiving
                                                 packet with CRC error */
    RFC_PROP_DONE_IDLE          = 0x3407,   /**< Carrier sense operation ended
                                                 because of idle channel */
    RFC_PROP_DONE_BUSY          = 0x3408,   /**< Carrier sense operation ended
                                                 because of busy channel */
    RFC_PROP_DONE_IDLETIMEOUT   = 0x3409,   /**< Carrier sense operation ended
                                                 because of timeout with
                                                 cs_conf.timeout_res = 1 */
    RFC_PROP_DONE_BUSYTIMEOUT   = 0x340A,   /**< Carrier sense operation ended
                                                 because of timeout with
                                                 cs_conf.timeout_res = 0 */
} rfc_prop_op_status_done_t;

/**
 * @brief   Operation finished with error
 */
typedef enum {
    RFC_PROP_ERROR_PAR      = 0x3800,   /**< Illegal parameter */
    RFC_PROP_ERROR_RXBUF    = 0x3801,   /**< No available Rx buffer at the
                                             start of a packet */
    RFC_PROP_ERROR_RXFULL   = 0x3802,   /**< Out of Rx buffer during reception
                                             in a partial read buffer */
    RFC_PROP_ERROR_NO_SETUP = 0x3803,   /**< Radio was not set up in proprietary
                                             mode */
    RFC_PROP_ERROR_NO_FS    = 0x3804,   /**< Synth was not programmed when
                                             running Rx or Tx */
    RFC_PROP_ERROR_RXOVF    = 0x3805,   /**< Rx overflow observed during
                                             operation */
    RFC_PROP_ERROR_TXUNF    = 0x3806,   /**< Tx underflow observed during
                                             operation */
} rfc_prop_op_status_error_t;
/** @} */

#ifdef __cplusplus
} /* end of extern "C" */
#endif

/** @} */
