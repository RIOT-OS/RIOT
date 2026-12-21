/*
 * SPDX-FileCopyrightText: 2026 Marian Buschsieweke
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/* Keep the symbols debuggers use to list the threads, as in the linker
 * scripts of the other CPUs */
SECTIONS
{
    .rodata :
    {
        KEEP (*(.openocd .openocd.*))
    } > ROM
}

INSERT AFTER .rodata;
