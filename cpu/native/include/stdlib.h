/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's stdlib.h, adds functions missing on old hosts
 */

/* no include guard: stdlib.h may be included repeatedly on purpose */
#include_next <stdlib.h>

#ifdef __APPLE__
#  include <AvailabilityMacros.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __APPLE__
#  if !defined(MAC_OS_X_VERSION_10_7) && !defined(NATIVE_STDLIB_DARWIN)
#    define NATIVE_STDLIB_DARWIN 1  /**< implemented in string_darwin.c */
void arc4random_buf(void *buf, size_t nbytes);
#  endif
#endif

#ifdef __cplusplus
}
#endif
