/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   String functions missing before Mac OS X 10.7
 */

#include <stdlib.h>
#include <string.h>

#ifdef NATIVE_STRING_DARWIN
size_t strnlen(const char *s, size_t maxlen)
{
    const char *end = memchr(s, '\0', maxlen);
    return end ? (size_t)(end - s) : maxlen;
}

char *strndup(const char *s, size_t n)
{
    size_t len = strnlen(s, n);
    char *res = malloc(len + 1);

    if (res) {
        memcpy(res, s, len);
        res[len] = '\0';
    }
    return res;
}
#endif

typedef int dont_be_pedantic;
