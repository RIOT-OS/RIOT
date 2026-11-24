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
 * @brief           CC26xx/CC13xx RF Core queue management
 *
 * The names are those of the TRM (SWCU185G, chapter 25) in lowercase with
 * underscores and without the type prefix of the fields, e.g. `pCurrEntry`
 * is `curr_entry` and `lenSz` is `lensz`.
 *
 * @author          Jean Pierre Dudey <jeandudey@hotmail.com>
 * @author          Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Data queue
 */
typedef struct {
    void *curr_entry; /**< Pointer to the data entry to be used */
    void *last_entry; /**< Last entry of the queue, NULL if the queue is circular */
} rfc_data_queue_t;

/**
 * @brief   Data entry status
 */
typedef enum {
    RFC_DATA_ENTRY_PENDING = 0,   /**< Entry not yet used */
    RFC_DATA_ENTRY_ACTIVE = 1,    /**< Entry in use by radio CPU */
    RFC_DATA_ENTRY_BUSY = 2,      /**< Entry being updated */
    RFC_DATA_ENTRY_FINISHED = 3,  /**< Radio CPU is finished accessing the entry */
    RFC_DATA_ENTRY_UNFINISHED = 4 /**< Finished, but the packet is not complete */
} rfc_data_entry_status_t;

/**
 * @brief   Data entry type
 */
typedef enum {
    RFC_DATA_ENTRY_TYPE_GEN  = 0,   /**< General type: Tx entry or single element Rx entry */
    RFC_DATA_ENTRY_TYPE_MULTI = 1,  /**< Multi-element Rx entry type */
    RFC_DATA_ENTRY_TYPE_PTR = 2,    /**< Pointer entry type */
    RFC_DATA_ENTRY_TYPE_PARTIAL = 3 /**< Partial read entry type */
} rfc_data_entry_type_t;

/**
 * @brief   Data entry configuration
 */
typedef struct {
    uint8_t type:2;     /**< Entry type, see rfc_data_entry_type_t */
    uint8_t lensz:2;    /**< Bytes of the length before each RX element, 0 for none */
    uint8_t irq_intv:4; /**< Partial read RX entries only: bytes between interrupts, 0 for 16 */
} rfc_data_entry_config_t;

/**
 * @brief   Data entry
 */
typedef struct {
    void *next_entry;               /**< Next entry in the queue, NULL if it is the last */
    uint8_t status;                 /**< Entry status, see rfc_data_entry_status_t */
    rfc_data_entry_config_t config; /**< Entry configuration */
    uint16_t length;                /**< Length of the data, or of the buffer of a pointer entry */
} rfc_data_entry_t;

/**
 * @brief   Data entry general
 */
typedef struct {
    void *next_entry;               /**< Next entry in the queue, NULL if it is the last */
    uint8_t status;                 /**< Entry status, see rfc_data_entry_status_t */
    rfc_data_entry_config_t config; /**< Entry configuration */
    uint16_t length;                /**< Length of the data, or of the buffer of a pointer entry */
    uint8_t data;                   /**< First byte of the data */
} rfc_data_entry_general_t;

#ifdef __cplusplus
} /* end of extern "C" */
#endif

/** @} */
