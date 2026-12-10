# Nix build environment support.
#


NIX ?= nix
NIX_FLAKE ?= $(RIOTBASE)
NIX_DEVELOP_FLAGS ?=

BOARD := $(strip $(BOARD))
BOARDSDIRS := $(EXTERNAL_BOARD_DIRS) $(RIOTBOARD)
BOARDDIR := $(abspath $(word 1,$(foreach dir,$(BOARDSDIRS),$(wildcard $(dir)/$(BOARD)/.))))

ifeq (,$(BOARDDIR))
  $(info Folders searched for the board: $(BOARDSDIRS))
  $(error The specified board $(BOARD) does not exist.)
endif

include $(RIOTBASE)/Makefile.features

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
  _NIX_ENV_DEFAULT := default
endif

# Native applications with SDL-backed displays need the larger native shell.
ifeq (native,$(_NIX_ENV_DEFAULT))
  ifneq (,$(filter lvgl lv_drivers u8g2 ucglib,$(USEPKG))$(filter lv_drivers_sdl u8g2_sdl ucglib_sdl,$(USEMODULE)))
    _NIX_ENV_DEFAULT := nativeFull
  endif
endif

# QEMU is only part of the full default shell. boards/microbit/Makefile.include
# sets RIOT_EMULATOR ?= qemu and is intentionally not read during early wrap.
ifeq (1,$(EMULATE))
  ifneq (,$(or $(filter qemu,$(RIOT_EMULATOR)),$(if $(RIOT_EMULATOR),,$(filter microbit,$(BOARD)))))
    _NIX_ENV_DEFAULT := default
  endif
endif

ifeq (,$(NIX_ENV))
  NIX_ENV := $(_NIX_ENV_DEFAULT)
endif

.PHONY: ..in-nix-shell info-nix-env

# Command-line variable assignments are propagated through MAKEFLAGS.
NIX_WRAPPED_GOALS := $(filter-out ..in-nix-shell info-nix-env,$(MAKECMDGOALS))
NIX_MAKE_JOBS := $(filter -j%,$(MAKEFLAGS))
NIX_INNER_MAKEFLAGS := $(filter-out -j% --jobserver-% BUILD_IN_NIX=% INSIDE_NIX=%,$(MAKEFLAGS))

ifeq (1,$(NIX_WRAP))
  .NOTPARALLEL:
  ifeq (,$(NIX_WRAPPED_GOALS))
    .DEFAULT_GOAL := ..in-nix-shell
  else
    $(foreach goal,$(NIX_WRAPPED_GOALS),$(eval $(goal): ..in-nix-shell ; @:))
    .DEFAULT_GOAL := $(firstword $(NIX_WRAPPED_GOALS))
  endif
endif

info-nix-env:
	@echo "NIX_ENV: $(NIX_ENV)"
	@echo "NIX_FLAKE: $(NIX_FLAKE)"
	@echo "NIX: $(NIX)"
	@echo "BUILD_IN_NIX: $(BUILD_IN_NIX)"
	@echo "INSIDE_NIX: $(INSIDE_NIX)"
	@echo "NIX_WRAP: $(NIX_WRAP)"

..in-nix-shell:
	@command -v $(NIX) >/dev/null 2>&1 || { \
		echo "BUILD_IN_NIX=1 but '$(NIX)' was not found in PATH."; \
		exit 1; \
	}
	@$(COLOR_ECHO) '$(COLOR_GREEN)Launching Nix shell "$(NIX_ENV)" for "$(if $(NIX_WRAPPED_GOALS),$(NIX_WRAPPED_GOALS),default goal)".$(COLOR_RESET)'
	@env MAKEFLAGS="$(subst ','\'',$(NIX_INNER_MAKEFLAGS))" \
		$(NIX) develop $(NIX_DEVELOP_FLAGS) '$(NIX_FLAKE)#$(NIX_ENV)' --command \
		$(MAKE) $(NIX_MAKE_JOBS) BUILD_IN_NIX=0 INSIDE_NIX=1 NIX_ENV='$(NIX_ENV)' \
		$(NIX_WRAPPED_GOALS)
