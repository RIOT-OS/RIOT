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
 * @brief           CC26xx/CC13xx RF Core common commands definitions
 *
 * The names are those of the TRM (SWCU185G, chapter 25) in lowercase with
 * underscores and without the type prefix of the fields, e.g. `startTrigger`
 * is `start_trigger` and `pNextOp` is `next_op`, with a few exceptions such as
 * `skip_no` for `nSkip`.
 *
 * @author          Jean Pierre Dudey <jeandudey@hotmail.com>
 * @author          Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <stdint.h>

#include "cc26xx_cc13xx_rfc_mailbox.h"
#include "cc26xx_cc13xx_rfc_queue.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Direct commands
 * @{
 */
#define RFC_CMD_ABORT (0x0401) /**< End the running command as soon as
                                    possible */
#define RFC_CMD_STOP  (0x0402) /**< Stop a running command gracefully */
#define RFC_CMD_GET_RSSI (0x0403) /**< Read the RSSI of the running receiver,
                                       returned in byte 2 of CMDSTA */
/** @} */

/**
 * @brief   RSSI in dBm that CMD_GET_RSSI returns in byte 2 of CMDSTA
 */
#define RFC_CMDSTA_RSSI(cmdsta) ((int8_t)((cmdsta) >> 16))

/**
 * @brief   RSSI that CMD_GET_RSSI returns when no RSSI is available
 */
#define RFC_RSSI_UNAVAILABLE (-128)

/**
 * @brief   Trigger of a radio operation command
 */
typedef struct {
    uint8_t type:4;       /**< Trigger type, RFC_TRIG_* */
    uint8_t ena_cmd:1;    /**< If 1, CMD_TRIGGER can be used as an alternative trigger */
    uint8_t trigger_no:2; /**< Number of the CMD_TRIGGER that triggers this action */
    uint8_t past_trig:1;  /**< Trigger in the past: 0 never, or an error for a start trigger,
                               1 as soon as possible */
} rfc_trigger_t;

/**
 * @brief   Condition for running the next command
 */
typedef struct {
    uint8_t rule:4;    /**< Rule for how to proceed, RFC_COND_* */
    uint8_t skip_no:4; /**< Number of skips + 1 if the rule involves skipping */
} rfc_cond_t;

/**
 * @brief   General radio operation command
 */
typedef struct {
    uint16_t command_no;         /**< Command ID number */
    volatile uint16_t status;    /**< Status of the command, updated by the radio CPU */
    void *next_op;               /**< Next command to run */
    rfc_ratmr_t start_time;      /**< Absolute or relative start time */
    rfc_trigger_t start_trigger; /**< Trigger that starts the command */
    rfc_cond_t condition;        /**< Condition for running the next command */
} rfc_op_t;

/**
 * @brief   CMD_FS
 * @{
 */
#define RFC_CMD_FS (0x0803) /**< CMD_FS command ID */
/**
 * @brief   Tune frequency synthesizer
 */
typedef struct {
    uint16_t command_no;         /**< Command ID number */
    volatile uint16_t status;    /**< Status of the command, updated by the radio CPU */
    void *next_op;               /**< Next command to run */
    rfc_ratmr_t start_time;      /**< Absolute or relative start time */
    rfc_trigger_t start_trigger; /**< Trigger that starts the command */
    rfc_cond_t condition;        /**< Condition for running the next command */
    uint16_t frequency;          /**< Frequency to tune to, in MHz */
    uint16_t fract_freq;         /**< Fractional part of the frequency, in 1/65536 MHz */
    struct {
        uint8_t txmode:1;        /**< 0 = start the synthesizer in RX mode, 1 = in TX mode */
        uint8_t ref_freq:6;      /**< Reference frequency: 0 the default, else 48 MHz / ref_freq
                                      (24 MHz on the CC13x0) */
    } synth_conf;                /**< Synthesizer configuration */
    uint8_t __dummy0;            /**< Reserved, always write 0 */
    uint8_t __dummy1;            /**< Reserved */
    uint8_t __dummy2;            /**< Reserved */
    uint16_t __dummy3;           /**< Reserved */
} rfc_cmd_fs_t;
/** @} */

/**
 * @brief   CMD_FS_POWERDOWN
 * @{
 */
#define RFC_CMD_FS_POWERDOWN (0x080D) /**< CMD_FS_POWERDOWN command ID */
/**
 * @brief   Power down the frequency synthesizer
 */
typedef struct {
    uint16_t command_no;         /**< Command ID number */
    volatile uint16_t status;    /**< Status of the command, updated by the radio CPU */
    void *next_op;               /**< Next command to run */
    rfc_ratmr_t start_time;      /**< Absolute or relative start time */
    rfc_trigger_t start_trigger; /**< Trigger that starts the command */
    rfc_cond_t condition;        /**< Condition for running the next command */
} rfc_cmd_fs_powerdown_t;
/** @} */

/**
 * @brief   CMD_SYNC_STOP_RAT
 * @{
 */
#define RFC_CMD_SYNC_STOP_RAT (0x0809) /**< CMD_SYNC_STOP_RAT command ID */
/**
 * @brief   Synchronize and Stop Radio Timer Command
 */
typedef struct {
    uint16_t command_no;         /**< Command ID number */
    volatile uint16_t status;    /**< Status of the command, updated by the radio CPU */
    void *next_op;               /**< Next command to run */
    rfc_ratmr_t start_time;      /**< Absolute or relative start time */
    rfc_trigger_t start_trigger; /**< Trigger that starts the command */
    rfc_cond_t condition;        /**< Condition for running the next command */
    uint16_t __dummy0;           /**< Reserved */
    rfc_ratmr_t rat0;            /**< Returned RAT value for the time when the RTC was zero */
} rfc_cmd_sync_stop_rat_t;
/** @} */

/**
 * @brief   CMD_SYNC_START_RAT
 * @{
 */
#define RFC_CMD_SYNC_START_RAT (0x080A) /**< CMD_SYNC_START_RAT command ID */
/**
 * @brief   Synchronously Start Radio Timer Command
 */
typedef struct {
    uint16_t command_no;         /**< Command ID number */
    volatile uint16_t status;    /**< Status of the command, updated by the radio CPU */
    void *next_op;               /**< Next command to run */
    rfc_ratmr_t start_time;      /**< Absolute or relative start time */
    rfc_trigger_t start_trigger; /**< Trigger that starts the command */
    rfc_cond_t condition;        /**< Condition for running the next command */
    uint16_t __dummy0;           /**< Reserved */
    rfc_ratmr_t rat0;            /**< RAT value returned by CMD_SYNC_STOP_RAT */
} rfc_cmd_sync_start_rat_t;
/** @} */

/**
 * @brief   CMD_SET_TX_POWER
 * @{
 */
#define RFC_CMD_SET_TX_POWER (0x0010) /**< CMD_SET_TX_POWER command ID */
/**
 * @brief   Set Transmit Power
 */
typedef struct {
    uint16_t command_no; /**< Command ID number */
    uint16_t tx_power;   /**< New TX power setting */
} __attribute__((aligned(4))) rfc_cmd_set_tx_power_t;
/** @} */

/**
 * @brief   CMD_SET_TX20_POWER
 * @{
 */
#define RFC_CMD_SET_TX20_POWER (0x0014) /**< CMD_SET_TX20_POWER command ID */
/**
 * @brief   Set Transmit Power of the 20 dBm PA
 *
 * Only allowed when the 20 dBm PA was selected by the radio setup command
 * (SWCU185G, section 25.3.3.2.17).
 */
typedef struct {
    uint16_t command_no; /**< Command ID number */
    uint16_t __dummy0;   /**< Reserved */
    uint32_t tx20_power; /**< New TX power setting of the 20 dBm PA */
} rfc_cmd_set_tx20_power_t;
/** @} */

/**
 * @brief   CMD_CLEAR_RX
 * @{
 */
#define RFC_CMD_CLEAR_RX (0x0008) /**< CMD_CLEAR_RX command ID */
/**
 * @brief   Clear all RX Queue Entries
 */
typedef struct {
    uint16_t command_no;     /**< Command ID number */
    uint16_t __dummy0;       /**< Reserved */
    rfc_data_queue_t *queue; /**< Queue to be cleared */
} rfc_cmd_clear_rx_t;
/** @} */

#ifdef __cplusplus
} /* end of extern "C" */
#endif

/** @} */
