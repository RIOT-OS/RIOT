PKG_NAME=tflite-micro
PKG_URL=https://github.com/tensorflow/tflite-micro
# sync from 2026.12.09
PKG_VERSION=3a4478b3c015170a56bf02fb50d85359a4cf61f3
PKG_LICENSE=Apache-2.0

include $(RIOTBASE)/pkg/pkg.mk

CFLAGS += -Wno-cast-align
CFLAGS += -Wno-maybe-uninitialized
CFLAGS += -Wno-pedantic
CFLAGS += -Wno-unused-parameter
# The DebugLog() functions forward their format string to vfprintf()
CFLAGS += -Wno-format-nonliteral

TFLITE_MODULES := \
    tflite-micro \
    tflite-micro-arena_allocator \
    tflite-micro-kernels \
    tflite-micro-kernels-cmsis_nn \
    tflite-micro-kernels-internal \
    tflite-micro-memory-planner \
    #

DIR_tflite-micro                    := tensorflow/lite/micro
DIR_tflite-micro-arena_allocator    := tensorflow/lite/micro/arena_allocator
DIR_tflite-micro-kernels            := tensorflow/lite/micro/kernels
DIR_tflite-micro-kernels-cmsis_nn   := tensorflow/lite/micro/kernels/cmsis_nn
DIR_tflite-micro-kernels-internal   := tensorflow/lite/micro/kernels/internal
DIR_tflite-micro-memory-planner     := tensorflow/lite/micro/memory_planner

TFLITE_MODULES_USED := $(filter $(TFLITE_MODULES),$(USEMODULE))

all: $(TFLITE_MODULES_USED)
	@:

.PHONY: tflite-%

tflite-%:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR)/$(DIR_$@) -f $(CURDIR)/$@.mk
