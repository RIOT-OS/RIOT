/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup         cpu_ch32v20x
 * @brief           Core types required by the WCH peripheral headers
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <stdint.h>

#ifdef __cplusplus
#  define __I    volatile
#else
#  define __I    volatile const
#endif
#define __IO     volatile

typedef int32_t s32;
typedef uint32_t u32;

typedef enum { NoREADY = 0, READY = 1 } ErrorStatus;
typedef enum { DISABLE = 0, ENABLE = 1 } FunctionalState;
typedef enum { RESET = 0, SET = 1 } FlagStatus, ITStatus;
