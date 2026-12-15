# define board aliases as follows
# BOARD_ALIAS += alias-name:real-name
BOARD_ALIAS += feather-nrf52840:adafruit-feather-nrf52840-express
BOARD_ALIAS += feather-nrf52840-sense:adafruit-feather-nrf52840-sense

# default to native32 or native64 depending on host platform. getconf reports
# the word size of the userland, which may differ from the kernel's (e.g. a
# 32 bit userland on a 64 bit ARM kernel). Also used by cpu/native.
NATIVE_HOST_ARCH_BIT := $(shell getconf LONG_BIT)
BOARD_ALIAS += native:native$(NATIVE_HOST_ARCH_BIT)

# include color echo macros
include $(RIOTMAKE)/utils/ansi.mk
include $(RIOTMAKE)/color.inc.mk

# if board is a known alias, have _BOARD_ALIAS_USED hold alias and board
_BOARD_ALIAS_USED := $(strip $(subst :, , $(filter $(BOARD):%, $(BOARD_ALIAS))))
ifneq (, $(_BOARD_ALIAS_USED))
  _alias := $(firstword $(_BOARD_ALIAS_USED))
  _board := $(lastword $(_BOARD_ALIAS_USED))
  # use real board name instead of alias from here on
  # we need to use override in case BOARD was specified on the command line
  override BOARD := $(_board)
  _boards_supported := $(BOARDS_SUPPORTED)
  _boards_unsupported := $(BOARDS_UNSUPPORTED)
  _test_blacklist := $(TEST_ON_CI_BLACKLIST)
  BOARDS_SUPPORTED += $(if $(filter $(_alias),$(_boards_supported)), $(_board))
  BOARDS_UNSUPPORTED += $(if $(filter $(_alias),$(_boards_unsupported)), $(_board))
  TEST_ON_CI_BLACKLIST += $(if $(filter $(_alias),$(_test_blacklist)), $(_board))
  # inform the user about the alias
  ifeq (native,$(_alias))
    $(call echoinfo,("using BOARD=\"$(_board)\" as \"$(_alias)\" on a $(NATIVE_HOST_ARCH_BIT)-bit system"))
  else
    $(call echoerr,("Warning: BOARD=\"$(_alias)\" is a deprecated alias."\
                    "Consider using BOARD=\"$(_board)\" instead."))
  endif
endif
