# Run make inside a Nix development shell
#
# With BUILD_IN_NIX=1, nothing is built on the host. Make only selects the
# development shell that contains the toolchain for BOARD and starts itself again
# inside of that shell, with the same goals, options and variables:
# 
# `nix develop` changes the environment, but does not isolate it from the host.
# So unlike with BUILD_IN_DOCKER, all goals run inside the shell, including those
# that access the hardware such as `flash`, `term` or `test`.
# Makefile.include includes this file instead of its own body.
#
# The shells are defined in `flake.nix` and selected in `nix-env.inc.mk`.W

ifeq (1,$(BUILD_IN_NIX))
  ifeq (1,$(BUILD_IN_DOCKER))
    $(error BUILD_IN_DOCKER and BUILD_IN_NIX are mutually exclusive!)
  endif
endif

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

# Defines the CPU, which determines the shell
include $(RIOTBASE)/Makefile.features
include $(RIOTMAKE)/nix-env.inc.mk

.PHONY: ..in-nix-shell info-nix-env

# Without any goals, the make inside the shell runs its default goal
NIX_WRAPPED_GOALS := $(filter-out ..in-nix-shell info-nix-env,$(MAKECMDGOALS))

ifeq (1,$(NIX_WRAP))
  .NOTPARALLEL:
  .DEFAULT_GOAL := ..in-nix-shell

  # Entering the shell once takes care of all goals, there is nothing left to do
  # for the individual goals and their prerequisites on the host.
  $(NIX_WRAPPED_GOALS): ..in-nix-shell
  %:: ; @:

  # Applications can define rules after including Makefile.include. The make inside
  # the shell runs them, so turn their recipes into silent no-ops on the host.
  ..in-nix-shell info-nix-env: SHELL := $(SHELL)
  SHELL := true
  .SILENT:
endif

info-nix-env:
	@echo "NIX_ENV: $(NIX_ENV)"
	@echo "NIX_FLAKE: $(NIX_FLAKE)"
	@echo "NIX: $(NIX)"
	@echo "BUILD_IN_NIX: $(BUILD_IN_NIX)"
	@echo "INSIDE_NIX: $(INSIDE_NIX)"
	@echo "NIX_WRAP: $(NIX_WRAP)"

# Options and command line variables are passed on by $(MAKE) via MAKEFLAGS
..in-nix-shell:
	@command -v $(firstword $(NIX)) >/dev/null 2>&1 || { \
		$(call sh_echoerr,("BUILD_IN_NIX=1 but \"$(firstword $(NIX))\" was not found in PATH.")); \
		exit 1; \
	}
	@$(call sh_echogreen,("Launching Nix shell \"$(NIX_ENV)\" for \"$(or $(NIX_WRAPPED_GOALS),default goal)\"."))
	@$(NIX) develop $(NIX_DEVELOP_FLAGS) '$(NIX_FLAKE)#$(NIX_ENV)' --command \
		$(MAKE) BUILD_IN_NIX=0 INSIDE_NIX=1 $(NIX_WRAPPED_GOALS)
