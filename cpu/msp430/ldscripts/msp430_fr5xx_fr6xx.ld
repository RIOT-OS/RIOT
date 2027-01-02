/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/* The FR5xx/FR6xx family uses FRAM instead of flash, which the vendor linker
 * scripts call FRAM instead of ROM. Provide an alias, so that common linker
 * scripts (e.g. xfa.ld) can be used unmodified. */
REGION_ALIAS("ROM", FRAM);

/* provide address for register maps by taking the address of the first
 * register (as provided by the vendor files) */
PROVIDE(PORT_1              = P1IN);
PROVIDE(PORT_2              = P2IN);
PROVIDE(PORT_3              = P3IN);
PROVIDE(PORT_4              = P4IN);
PROVIDE(PORT_5              = P5IN);
PROVIDE(PORT_6              = P6IN);
PROVIDE(PORT_7              = P7IN);
PROVIDE(PORT_8              = P8IN);
PROVIDE(PORT_9              = P9IN);
PROVIDE(PORT_10             = P10IN);
PROVIDE(PORT_J              = PJIN);

PROVIDE(TIMER_A             = TA0CTL);
PROVIDE(TIMER_B             = TB0CTL);
PROVIDE(TIMER_A_IRQFLAGS    = TA0IV);
PROVIDE(TIMER_B_IRQFLAGS    = TB0IV);

PROVIDE(EUSCI_A0            = UCA0CTLW0);
PROVIDE(EUSCI_A1            = UCA1CTLW0);
PROVIDE(EUSCI_A2            = UCA2CTLW0);
PROVIDE(EUSCI_A3            = UCA3CTLW0);
