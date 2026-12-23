@defgroup       cpu_msp430              TI MSP430
@ingroup        cpu
@brief          Texas Instruments MSP430 specific code

Support for [TI MSP430] CPU architecture. Check the [MSP430 Dev Guide Book]
for an overview and a starting point for the CPU architecture. See
[MSP430 Programming With JTAG] on how to interface with the MCUs.

[TI MSP430]: https://www.ti.com/microcontrollers-mcus-processors/msp430-microcontrollers/overview.html
[MSP430 Dev Guide Book]: https://www.ti.com/lit/ug/slau840a/slau840a.pdf
[MSP430 Programming With JTAG]: https://www.ti.com/lit/ug/slau320aj/slau320aj.pdf

@defgroup       cpu_msp430_f2xx_g2xx   MSP430 F2xx/G2xx MCU family
@ingroup        cpu_msp430
@brief          Common code for the MSP430 F2xx/G2xx MCU family

This module contains code common to all of the [MSP430 F2xx/G2xx] MCU family.

[MSP430 F2xx/G2xx]: https://www.ti.com/lit/ug/slau144k/slau144k.pdf

@defgroup       cpu_msp430_x1xx        MSP430 x1xx MCU family
@ingroup        cpu_msp430
@brief          Common code for the MSP430 x1xx MCU family

This module contains code common to all of the [MSP430 x1xx] MCU family.

[MSP430 x1xx]: https://www.ti.com/lit/ug/slau049f/slau049f.pdf

@defgroup       cpu_msp430_fr5xx_fr6xx MSP430 FR5xx/FR6xx MCU family
@ingroup        cpu_msp430
@brief          Common code for the MSP430 FR5xx/FR6xx MCU family

This module contains code common to all of the [MSP430 FR5xx/FR6xx] MCU family.
These MCUs use FRAM instead of flash and have an MSP430X CPU. RIOT uses the
small memory model, so code and data are limited to the lower 64 KiB of the
address space.

[MSP430 FR5xx/FR6xx]: https://www.ti.com/lit/ug/slau367p/slau367p.pdf
