/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's errno.h, adds error codes missing on old hosts
 */

/* no include guard: the host's header has its own */
#include_next <errno.h>

#ifdef __cplusplus
extern "C" {
#endif

/* missing before Mac OS X 10.7, same values as there */
#ifdef __APPLE__
#  ifndef ENOTRECOVERABLE
#    define ENOTRECOVERABLE 104     /**< State not recoverable */
#  endif
#  ifndef EOWNERDEAD
#    define EOWNERDEAD      105     /**< Previous owner died */
#  endif
#endif

#ifdef __cplusplus
}
#endif
