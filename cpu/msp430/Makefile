MODULE = cpu

DIRS := periph

# The MSP430 x1xx and F2xx/G2xx families use the Basic Clock System (BCS),
# the FR5xx/FR6xx family uses the (incompatible) Clock System (CS)
SRC := $(filter-out clock_bcs.c clock_cs.c,$(wildcard *.c))
ifeq (msp430_fr5xx_fr6xx,$(CPU_FAM))
  SRC += clock_cs.c
else
  SRC += clock_bcs.c
endif

include $(RIOTBASE)/Makefile.base
