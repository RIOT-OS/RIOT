/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   libc functions missing on Darwin, most only before Mac OS X 10.7
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __APPLE__
void explicit_bzero(void *buf, size_t len)
{
    memset(buf, 0, len);
    /* the compiler must assume that the zeros are read here */
    __asm__ volatile ("" : : "r" (buf) : "memory");
}
#endif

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

#ifdef NATIVE_STDLIB_DARWIN
void arc4random_buf(void *buf, size_t nbytes)
{
    uint8_t *pos = buf;

    while (nbytes > 0) {
        uint32_t random = arc4random();
        size_t n = nbytes < sizeof(random) ? nbytes : sizeof(random);
        memcpy(pos, &random, n);
        pos += n;
        nbytes -= n;
    }
}
#endif

typedef int dont_be_pedantic;
