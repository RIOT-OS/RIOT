# Select the Nix development shell for the CPU of the board
#
# The shells are defined in `flake.nix`. Set NIX_ENV to use a different one, e.g.
# `NIX_ENV=nativeFull` for native applications that need SDL2.

# Shells for specific CPUs
_NIX_ENV_BY_CPU_arm7tdmi_gba := gba
_NIX_ENV_BY_CPU_atxmega := avr
_NIX_ENV_BY_CPU_cc2538 := cc2538
_NIX_ENV_BY_CPU_kinetis := kinetis
_NIX_ENV_BY_CPU_lpc1768 := lpc
_NIX_ENV_BY_CPU_lpc23xx := lpc
_NIX_ENV_BY_CPU_msp430 := msp430
_NIX_ENV_BY_CPU_native := native
_NIX_ENV_BY_CPU_rp2350_arm := rp-pico
_NIX_ENV_BY_CPU_rp2350_riscv := rp-pico
_NIX_ENV_BY_CPU_rpx0xx := rp-pico
_NIX_ENV_BY_CPU_stm32 := stm32

# Generic shells for all other CPUs of an architecture
_NIX_ENV_BY_ARCH_armv4t := arm
_NIX_ENV_BY_ARCH_armv6m := arm
_NIX_ENV_BY_ARCH_armv7m := arm
_NIX_ENV_BY_ARCH_armv8m := arm
_NIX_ENV_BY_ARCH_msp430 := msp430
_NIX_ENV_BY_ARCH_rv32 := riscv
_NIX_ENV_BY_ARCH_rv64 := riscv
_NIX_ENV_BY_ARCH_xtensa := esp

ifneq (,$(_NIX_ENV_BY_CPU_$(CPU)))
  _NIX_ENV_DEFAULT := $(_NIX_ENV_BY_CPU_$(CPU))
else ifneq (,$(filter atmega%,$(CPU)))
  _NIX_ENV_DEFAULT := avr
else ifneq (,$(filter cc26%,$(CPU)))
  _NIX_ENV_DEFAULT := cc26xx
else ifneq (,$(filter esp%,$(CPU)))
  _NIX_ENV_DEFAULT := esp
else ifneq (,$(filter nrf%,$(CPU)))
  _NIX_ENV_DEFAULT := nrf
else ifneq (,$(filter sam%,$(CPU)))
  _NIX_ENV_DEFAULT := sam
else ifneq (,$(_NIX_ENV_BY_ARCH_$(CPU_ARCH)))
  _NIX_ENV_DEFAULT := $(_NIX_ENV_BY_ARCH_$(CPU_ARCH))
else
  _NIX_ENV_DEFAULT :=
endif

# QEMU is only part of the full default shell.
ifeq (1-qemu,$(EMULATE)-$(RIOT_EMULATOR))
  _NIX_ENV_DEFAULT := default
endif

ifeq (,$(NIX_ENV))
  ifeq (,$(_NIX_ENV_DEFAULT))
    $(error Unknown Nix shell for CPU '$(CPU)' (CPU_ARCH='$(CPU_ARCH)'). Add a mapping here or set NIX_ENV explicitly)
  endif
  NIX_ENV := $(_NIX_ENV_DEFAULT)
endif
