PKG_NAME=msp430_support_files
# TI only provides a .zip download, use a git mirror instead
PKG_URL=https://github.com/RIOT-OS/msp430-support-files/
# Build 1.212 (GCC)
PKG_VERSION=baec64e691f186dea732dddb196bb8df983ea150828655f48e3676fd507241ca
PKG_LICENSE=BSD-3-Clause

# Only fetch the files required for all the MSP430 MCUs supported.
# Extend the list for new models.
MSP430_SUPPORTED_MODELS  = msp430f1611
MSP430_SUPPORTED_MODELS += msp430f1612
MSP430_SUPPORTED_MODELS += msp430f2617
MSP430_SUPPORTED_MODELS += msp430f2618
MSP430_SUPPORTED_MODELS += msp430fr5994

PKG_SPARSE_PATHS  = Revisions_Header.txt
PKG_SPARSE_PATHS += include/devices.csv
PKG_SPARSE_PATHS += include/in430.h
PKG_SPARSE_PATHS += include/iomacros.h
PKG_SPARSE_PATHS += include/legacy.h
PKG_SPARSE_PATHS += include/msp430.h
PKG_SPARSE_PATHS += $(strip $(foreach m,$(MSP430_SUPPORTED_MODELS),\
                      include/$(m).h include/$(m).ld include/$(m)_symbols.ld))

include $(RIOTBASE)/pkg/pkg.mk

# Header and linker script only package, nothing to build.
all:
	@:
