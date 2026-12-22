/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's string.h, adds functions missing on Darwin
 */

/* no include guard: string.h may be included repeatedly on purpose */
#include_next <string.h>

#ifdef __APPLE__
#  ifdef __cplusplus
extern "C" {
#  endif
void explicit_bzero(void *buf, size_t len);
#  ifdef __cplusplus
}
#  endif

#  include <AvailabilityMacros.h>
#  if !defined(MAC_OS_X_VERSION_10_7) && !defined(NATIVE_STRING_DARWIN)
#    define NATIVE_STRING_DARWIN 1  /**< implemented in string_darwin.c */
#    ifdef __cplusplus
extern "C" {
#    endif
size_t strnlen(const char *s, size_t maxlen);
char *strndup(const char *s, size_t n);
#    ifdef __cplusplus
}
#    endif
#  endif
#endif
