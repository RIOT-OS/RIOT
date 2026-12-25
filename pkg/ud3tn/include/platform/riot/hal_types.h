/* 
 * SPDX-FileCopyrightText: 2026 HAW Hamburg
 * SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
 */
/**
 * @file
 * @brief RIOT-specific types and timeout limits for the uD3TN HAL.
 */
#ifndef PLATFORM_RIOT_HAL_TYPES_H
#define PLATFORM_RIOT_HAL_TYPES_H

#include <stdint.h>

#include "platform/posix/simple_queue.h"
#include "sema.h"
#include "thread.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief HAL semaphore handle backed by a RIOT semaphore.
 */
typedef struct Semaphore {
    sema_t sem;
} *Semaphore_t;

/**
 * @brief HAL queue identifier backed by the RIOT queue implementation.
 */
#define QueueIdentifier_t Queue_t *

/**
 * @brief HAL task identifier represented by a RIOT kernel process ID.
 */
#define TaskIdentifier_t kernel_pid_t

/**
 * @brief Timeout threshold in milliseconds above which a semaphore wait
 * blocks indefinitely.
 */
#define HAL_SEMAPHORE_MAX_DELAY_MS UINT32_MAX

/**
 * @brief Timeout threshold in milliseconds above which a queue wait blocks
 * indefinitely.
 */
#define HAL_QUEUE_MAX_DELAY_MS HAL_SEMAPHORE_MAX_DELAY_MS

#ifdef __cplusplus
}
#endif

#endif /* PLATFORM_RIOT_HAL_TYPES_H */
