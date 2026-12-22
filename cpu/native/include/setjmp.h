/*
 * SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @brief   Wrapper of the host's setjmp.h, adds attributes missing on old hosts
 */

/* no include guard: the host's header has its own */
#include_next <setjmp.h>

#ifdef __APPLE__
#  ifdef __cplusplus
extern "C" {
#  endif
/* not declared as noreturn by old Darwin versions */
__attribute__((noreturn)) void longjmp(jmp_buf env, int val);
__attribute__((noreturn)) void _longjmp(jmp_buf env, int val);
#  ifdef __cplusplus
}
#  endif
#endif
