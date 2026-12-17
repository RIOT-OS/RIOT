PKG_NAME=cmsis
PKG_URL=https://github.com/ARM-software/CMSIS_5
PKG_VERSION=2b7495b8535bdcb306dac29b9ded4cfb679d7e5c  # 5.9.0
PKG_LICENSE=Apache-2.0

CMSIS_DSP_MODULES =              \
  cmsis-dsp_basicmathfunctions   \
  cmsis-dsp_commontables         \
  cmsis-dsp_complexmathfunctions \
  cmsis-dsp_controllerfunctions  \
  cmsis-dsp_fastmathfunctions    \
  cmsis-dsp_filteringfunctions   \
  cmsis-dsp_matrixfunctions      \
  cmsis-dsp_statisticsfunctions  \
  cmsis-dsp_supportfunctions     \
  cmsis-dsp_transformfunctions   \
  #

CMSIS_DSP_MODULES_USED = $(filter $(CMSIS_DSP_MODULES),$(USEMODULE))

PKG_SPARSE_PATHS=CMSIS/Core/Include

ifneq (,$(CMSIS_DSP_MODULES_USED))
  PKG_SPARSE_PATHS+=CMSIS/DSP
endif


include $(RIOTBASE)/pkg/pkg.mk

CFLAGS += -Wno-cast-align

DIR_basicmathfunctions      := BasicMathFunctions
DIR_commontables            := CommonTables
DIR_complexmathfunctions    := ComplexMathFunctions
DIR_controllerfunctions     := ControllerFunctions
DIR_fastmathfunctions       := FastMathFunctions
DIR_filteringfunctions      := FilteringFunctions
DIR_matrixfunctions         := MatrixFunctions
DIR_statisticsfunctions     := StatisticsFunctions
DIR_supportfunctions        := SupportFunctions
DIR_transformfunctions      := TransformFunctions

.PHONY: cmsis-dsp_%

all: $(CMSIS_DSP_MODULES_USED)

cmsis-dsp_%:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR)/CMSIS/DSP/Source/$(DIR_$*) -f $(CURDIR)/Makefile.cmsis-dsp MODULE=$@
