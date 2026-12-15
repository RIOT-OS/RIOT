@defgroup pkg_msp430_support_files   TI MSP430 GCC support files
@ingroup  pkg
@brief    Provides the vendor headers and linker scripts for MSP430 MCUs

# Introduction

The MSP430 GCC support files by Texas Instruments contain the device
specific header files (register definitions), linker scripts and the
`devices.csv` device description used by `msp430-elf-gcc -mmcu=...`.

This package is used automatically by all MSP430 based boards. Only the
files of the MCUs supported by RIOT are fetched (sparse checkout).

TI only distributes the support files as a `.zip` archive, therefore a git
mirror of the extracted archive is used. The version can be checked in
`Revisions_Header.txt` of the package.

To use a different copy of the support files (e.g. from a local TI
installation), set `MSP430_SUPPORT_FILES` to its path. The directory must
contain an `include` folder with the headers and linker scripts.

# License

Licensed under BSD-3-Clause.

@see      https://www.ti.com/tool/MSP430-GCC-OPENSOURCE
