# This must be a different name than 'board' as it is implemented by 'native'
MODULE = board_external_native

# This is a bit of a hack. The last part of $(BOARDDIR) is either 'native32'
# or 'native64', but it points to the board directory here in the test, but
# we want to include the original 'native32'/'native64' board folder.
# We can not use $(BOARD) here, because it might be set to 'native'.
DIRS += $(RIOTBOARD)/$(notdir $(BOARDDIR))

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
