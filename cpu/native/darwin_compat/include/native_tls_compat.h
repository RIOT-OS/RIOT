/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @file
 * @ingroup cpu_native
 * @brief   Replacement of thread local variables on macOS
 *
 * Thread local storage requires Mac OS X 10.7 and support by the compiler. GCC
 * always emulates it on macOS. The emulation calls malloc(), which is
 * overridden by RIOT and needs these variables itself.
 */

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* GCC also reports this feature if it emulates it */
#ifdef __clang__
#  if __has_feature(tls)
#    define NATIVE_TLS_NATIVE 1     /**< `__thread` works without emulation */
#  endif
#endif

#if !defined(NATIVE_TLS_NATIVE) || defined(DOXYGEN)
/**
 * @brief   The variables of @ref native_tls_t replace the thread local ones
 */
#define NATIVE_TLS_COMPAT 1

/**
 * @brief   State of a host thread
 */
typedef struct {
    volatile int pending_syscalls;  /**< pending system calls */
    unsigned host_calls;            /**< host thread management calls in progress */
    void *self;                     /**< native thread, NULL for the main host thread */
    bool exited;                    /**< only running host libc exit code */
} native_tls_t;

/**
 * @brief   Get the state of the calling host thread
 */
native_tls_t *_native_tls(void);

/**
 * @brief   Set the state of the calling host thread
 *
 * @param[in]   tls     memory used for the state, must be zero initialized
 */
void _native_tls_set(native_tls_t *tls);

/**
 * @brief   Prepare the use of @ref _native_tls_set
 */
void _native_tls_init(void);

/**
 * @brief   Number of currently pending system calls of the calling host thread
 */
#define _native_pending_syscalls (_native_tls()->pending_syscalls)
#endif

#ifdef __cplusplus
}
#endif
