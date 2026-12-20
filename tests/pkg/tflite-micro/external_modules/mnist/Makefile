MODULE = mnist

SRCXXEXT = cc

CXXEXFLAGS += -Wno-unused-parameter
CXXEXFLAGS += -Wno-type-limits

CFLAGS += -Wno-pedantic

# Add the tensorflow lite quantized model as a blob
BLOBS += model.tflite

# Add the input digit image as blob
BLOBS += digit

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
