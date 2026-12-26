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

#include <AvailabilityMacros.h>

#ifdef __cplusplus
extern "C" {
#endif

/* missing before Mac OS X 10.7 */
#if (MAC_OS_X_VERSION_MIN_REQUIRED < 1070) && !defined(DOXYGEN)
void arc4random_buf(void *buf, size_t nbytes);
#endif

#ifdef __cplusplus
}
#endif
