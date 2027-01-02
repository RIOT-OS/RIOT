# The module name would otherwise default to `cpu`, which clashes with the
# module of the CPU itself.
MODULE = cpus

# SORT THIS ALPHABETICALLY BY COMMON CPU MODULE NAME!
ifneq (,$(filter cpu_common_ch32fv2x_v3x,$(USEMODULE)))
  DIRS += $(RIOTCPU)/common/ch32fv2x_v3x
endif
ifneq (,$(filter cpu_common_qingke,$(USEMODULE)))
  DIRS += $(RIOTCPU)/common/qingke
endif
ifneq (,$(filter cpu_common_rp2,$(USEMODULE)))
  DIRS += $(RIOTCPU)/common/rp2
endif
ifneq (,$(filter cpu_common_rp2350,$(USEMODULE)))
  DIRS += $(RIOTCPU)/common/rp2350
endif

include $(RIOTBASE)/Makefile.base
