/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         cpu_ch32v30x
 * @brief           CH32V30x core configuration
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include "cpu_conf_common.h"

/** PFIC vectors: 16 core and 88 peripheral interrupts. */
#define PFIC_NUM_INTERRUPTS     (104)
