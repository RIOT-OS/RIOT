/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Replacement of thread local variables on macOS
 */

#include "native_tls_compat.h"

#ifdef NATIVE_TLS_COMPAT

#include <dlfcn.h>
#include <err.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>

/* The module posix_pthread provides RIOT implementations of these functions, so
 * the host ones have to be looked up explicitly. */
static int (*real_pthread_key_create)(pthread_key_t *key, void (*destructor)(void *));
static int (*real_pthread_setspecific)(pthread_key_t key, const void *value);
static void *(*real_pthread_getspecific)(pthread_key_t key);

static pthread_key_t _tls_key;
static bool _tls_ready;
static native_tls_t _tls_main;

native_tls_t *_native_tls(void)
{
    /* malloc() already gets here before native_cpu_init() */
    native_tls_t *tls = _tls_ready ? real_pthread_getspecific(_tls_key) : NULL;
    return tls ? tls : &_tls_main;
}

void _native_tls_set(native_tls_t *tls)
{
    if (real_pthread_setspecific(_tls_key, tls) != 0) {
        errx(EXIT_FAILURE, "native: pthread_setspecific() failed");
    }
}

void _native_tls_init(void)
{
    *(void **)&real_pthread_key_create = dlsym(RTLD_NEXT, "pthread_key_create");
    *(void **)&real_pthread_setspecific = dlsym(RTLD_NEXT, "pthread_setspecific");
    *(void **)&real_pthread_getspecific = dlsym(RTLD_NEXT, "pthread_getspecific");

    if (!real_pthread_key_create || !real_pthread_setspecific || !real_pthread_getspecific) {
        errx(EXIT_FAILURE, "native: failed to look up the functions for thread specific data");
    }
    if (real_pthread_key_create(&_tls_key, NULL) != 0) {
        errx(EXIT_FAILURE, "native: pthread_key_create() failed");
    }
    _tls_ready = true;
}

#else
typedef int dont_be_pedantic;
#endif
