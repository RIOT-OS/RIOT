/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     pkg_coremark
 * @{
 *
 * @file
 * @brief       RIOT interface to the CoreMark benchmark
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Run the CoreMark benchmark
 *
 * This is the upstream CoreMark `main()` function, renamed at compile time.
 * The results are printed to stdout. With the default configuration, the
 * function blocks for at least 10 seconds.
 *
 * @note    The calling thread needs a sufficiently large stack, as printing
 *          floating point values is involved.
 *
 * @return  always 0, check the output for errors
 */
int coremark_main(void);

#ifdef __cplusplus
}
#endif

/** @} */
