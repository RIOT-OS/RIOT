PKG_NAME=cmsis-nn
PKG_URL=https://github.com/ARM-software/CMSIS-NN
# v8.0.0-28-g773c0ca2
PKG_VERSION=773c0ca2cb7ea7f04199837dbbfcbc042594f1e8
PKG_LICENSE=Apache-2.0

include $(RIOTBASE)/pkg/pkg.mk

DIR_cmsis-nn_activation     := ActivationFunctions
DIR_cmsis-nn_basicmath      := BasicMathFunctions
DIR_cmsis-nn_concatenation  := ConcatenationFunctions
DIR_cmsis-nn_convolution    := ConvolutionFunctions
DIR_cmsis-nn_fullyconnected := FullyConnectedFunctions
DIR_cmsis-nn_lstm           := LSTMFunctions
DIR_cmsis-nn_nnsupport      := NNSupportFunctions
DIR_cmsis-nn_pad            := PadFunctions
DIR_cmsis-nn_pooling        := PoolingFunctions
DIR_cmsis-nn_reshape        := ReshapeFunctions
DIR_cmsis-nn_softmax        := SoftmaxFunctions
DIR_cmsis-nn_svdf           := SVDFunctions
DIR_cmsis-nn_transpose      := TransposeFunctions

CMSIS_NN_MODULES_USED := $(filter cmsis-nn_%,$(USEMODULE))

.PHONY: cmsis-nn_%

all: $(CMSIS_NN_MODULES_USED)
	@:

cmsis-nn_%:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR)/Source/$(DIR_$@) -f $(CURDIR)/Makefile.module MODULE=$@
