include ../Makefile.core_common

USEMODULE += core_thread_flags
USEMODULE += xtimer

# microbit qemu timing is off
TEST_ON_CI_BLACKLIST += microbit
# CI load can mean the timing is off
TEST_ON_CI_BLACKLIST += native32 native64

include $(RIOTBASE)/Makefile.include
