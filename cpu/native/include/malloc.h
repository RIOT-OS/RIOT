/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's malloc.h, which is missing on Darwin
 */

/* no include guard: the host's header has its own */
#ifndef __APPLE__
#  include_next <malloc.h>
#else
/* Don't include stdlib.h, it defines the types of the host's pthread.h, which
 * conflict with those of the module pthread */
#  include <stddef.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __APPLE__
void *malloc(size_t size);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);
#endif

#ifdef __cplusplus
}
#endif
