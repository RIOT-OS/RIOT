PKG_NAME = ud3tn
PKG_URL = https://gitlab.com/d3tn/ud3tn.git
# PKG_Version = v0.13.0
PKG_VERSION = 7b0fd79924d844ded7b75ab4611d9f24933540e6
PKG_LICENSE = Apache-2.0

include $(RIOTBASE)/pkg/pkg.mk

CFLAGS += -Wno-unused-parameter
CFLAGS += -Wno-discarded-qualifiers
CFLAGS += -Wno-unused-function

UD3TN_SRC_DIR = $(PKG_SOURCE_DIR)
UD3TN_RIOT_DIR = $(RIOTBASE)/pkg/ud3tn

UD3TN_COMPONENTS =  ud3tn_util ud3tn_aap ud3tn_aap2 ud3tn_agents ud3tn_bundle6 ud3tn_bundle7 ud3tn_cla \
                   ud3tn_cla_riot ud3tn_platform ud3tn_spp ud3tn_ud3tn ud3tn_aap2generated

.PHONY: all $(UD3TN_COMPONENTS)

all: $(UD3TN_COMPONENTS)

ud3tn_aap2:
	$(QQ)"$(MAKE)" -C $(UD3TN_RIOT_DIR)/components/aap2 UD3TN_SRC_DIR=$(UD3TN_SRC_DIR)

ud3tn_cla_riot:
	$(QQ)"$(MAKE)" -C $(UD3TN_RIOT_DIR)/components/cla/riot UD3TN_SRC_DIR=$(UD3TN_SRC_DIR)

ud3tn_platform:
	$(QQ)"$(MAKE)" -C $(UD3TN_RIOT_DIR)/components/platform/riot UD3TN_SRC_DIR=$(UD3TN_SRC_DIR)



ud3tn_util:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/external/util/src \
        -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_util

ud3tn_aap:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/aap \
        -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_aap




ud3tn_agents:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/agents -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_agents

ud3tn_bundle6:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/bundle6 -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_bundle6

ud3tn_bundle7:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/bundle7 -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_bundle7

ud3tn_cla:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/cla -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_cla



ud3tn_spp:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/spp -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_spp

ud3tn_ud3tn:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/components/ud3tn -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_ud3tn

ud3tn_aap2generated:
	$(QQ)"$(MAKE)" -C $(UD3TN_SRC_DIR)/generated/aap2 -f $(RIOTBASE)/Makefile.base MODULE=ud3tn_aap2generated
