/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's string.h, adds functions missing on macOS
 */

/* no include guard: string.h may be included repeatedly on purpose */
#include_next <string.h>

#include <AvailabilityMacros.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DOXYGEN /* part of the documentation of the host */
/* not provided by any version of macOS, which has memset_s() instead */
void explicit_bzero(void *buf, size_t len);

/* missing before Mac OS X 10.7 */
#if MAC_OS_X_VERSION_MIN_REQUIRED < 1070
size_t strnlen(const char *s, size_t maxlen);
char *strndup(const char *s, size_t n);
#endif
#endif /* DOXYGEN */

#ifdef __cplusplus
}
#endif
