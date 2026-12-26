/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Replacement of malloc.h, macOS only provides malloc/malloc.h
 */

#pragma once

/* Don't include stdlib.h, it defines the types of the host's pthread.h, which
 * conflict with those of the module pthread */
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DOXYGEN /* part of the documentation of the host */
void *malloc(size_t size);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);
#endif

#ifdef __cplusplus
}
#endif
