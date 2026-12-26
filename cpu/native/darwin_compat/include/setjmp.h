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

#include <AvailabilityMacros.h>

#ifdef __cplusplus
extern "C" {
#endif

/* not declared as noreturn before OS X 10.8 */
#if (MAC_OS_X_VERSION_MIN_REQUIRED < 1080) && !defined(DOXYGEN)
__attribute__((noreturn)) void longjmp(jmp_buf env, int val);
__attribute__((noreturn)) void _longjmp(jmp_buf env, int val);
#endif

#ifdef __cplusplus
}
#endif
