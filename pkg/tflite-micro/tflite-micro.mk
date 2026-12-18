MODULE = tflite-micro

SRCXXEXT = cc
# Exclude the unit tests and the code only used by them
SRCXXEXCLUDE = $(wildcard *_test.$(SRCXXEXT))
SRCXXEXCLUDE += fake_micro_context.cc
SRCXXEXCLUDE += mock_micro_graph.cc
SRCXXEXCLUDE += test_helper_custom_ops.cc
SRCXXEXCLUDE += test_helpers.cc

include $(RIOTBASE)/Makefile.base
