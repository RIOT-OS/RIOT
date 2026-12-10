MODULE = tflite-micro-kernels

SRCXXEXT = cc
# Exclude the unit tests and the code only used by them
SRCXXEXCLUDE = $(wildcard *_test.$(SRCXXEXT))
SRCXXEXCLUDE += $(wildcard *_flexbuffers_generated_data.$(SRCXXEXT))
SRCXXEXCLUDE += conv_test_common.cc
SRCXXEXCLUDE += kernel_runner.cc

# The CMSIS-NN kernels replace the reference kernels with the same file name
ifneq (,$(filter tflite-micro-kernels-cmsis_nn,$(USEMODULE)))
  SRCXXEXCLUDE += $(notdir $(wildcard cmsis_nn/*.$(SRCXXEXT)))
endif

include $(RIOTBASE)/Makefile.base
