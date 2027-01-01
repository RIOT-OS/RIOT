PKG_NAME=nrfx
PKG_URL=https://github.com/NordicSemiconductor/nrfx
# Release 4.7.1
PKG_VERSION=5822caf07442042310103c391dd91cbcaaaa1beb
PKG_LICENSE=BSD-3-Clause

# This package serves two purposes. It can be added with `USEPKG += nrfx` just
# like normal, but it is also called by `cpu/nrf5x_common/Makefile.include` to
# fetch the nRF5x vendor headers.
# If the full `nrfx` package is used, this will always cause a full checkout,
# otherwise the vendor headers will be fetched with a sparse checkout,
# since the repository is multiple 100MBs big.
# The vendor headers are used in place, from the MDK folder of the package:
# they include each other with paths relative to this folder.
NRFX_MDK = bsp/stable/mdk

NRFX_HEADERS_nrf51  = $(NRFX_MDK)/nrf51/nrf51.h
NRFX_HEADERS_nrf51 += $(NRFX_MDK)/nrf51/nrf51_bitfields.h
NRFX_HEADERS_nrf51 += $(NRFX_MDK)/nrf51/system_nrf51.h
NRFX_HEADERS_nrf51 += $(NRFX_MDK)/nrf51/nrf51822/nrf51822_peripherals.h

NRFX_HEADERS_nrf52  = $(NRFX_MDK)/nrf52/nrf52.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/system_nrf52.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52832/nrf52832_peripherals.h

NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52805/nrf52805.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52805/nrf52805_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52805/nrf52805_peripherals.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52805/system_nrf52805.h

NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52810/nrf52810.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52810/nrf52810_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52810/nrf52810_name_change.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52810/nrf52810_peripherals.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52810/system_nrf52810.h

NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52811/nrf52811.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52811/nrf52811_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52811/nrf52811_peripherals.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52811/system_nrf52811.h

NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52820/nrf52820.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52820/nrf52820_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52820/nrf52820_peripherals.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52820/system_nrf52820.h

NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52833/nrf52833.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52833/nrf52833_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52833/nrf52833_peripherals.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52833/system_nrf52833.h

NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52840/nrf52840.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52840/nrf52840_bitfields.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52840/nrf52840_name_change.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52840/nrf52840_peripherals.h
NRFX_HEADERS_nrf52 += $(NRFX_MDK)/nrf52/nrf52840/system_nrf52840.h

NRFX_HEADERS_nrf53  = $(NRFX_MDK)/nrf53/nrf5340/nrf5340_application.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_application_bitfields.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_application_name_change.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_application_peripherals.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/system_nrf5340_application.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_network.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_network_bitfields.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_network_name_change.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/nrf5340_network_peripherals.h
NRFX_HEADERS_nrf53 += $(NRFX_MDK)/nrf53/nrf5340/system_nrf5340_network.h

NRFX_HEADERS_nrf9160  = $(NRFX_MDK)/nrf91/nrf91_name_change.h
NRFX_HEADERS_nrf9160 += $(NRFX_MDK)/nrf91/nrf9160/nrf9160.h
NRFX_HEADERS_nrf9160 += $(NRFX_MDK)/nrf91/nrf9160/nrf9160_bitfields.h
NRFX_HEADERS_nrf9160 += $(NRFX_MDK)/nrf91/nrf9160/nrf9160_peripherals.h
NRFX_HEADERS_nrf9160 += $(NRFX_MDK)/nrf91/nrf9160/system_nrf9160.h

NRFX_HEADERS_nrf54l  = $(NRFX_MDK)/common/compiler_abstraction.h
NRFX_HEADERS_nrf54l += $(NRFX_MDK)/common/system_nrf.h
NRFX_HEADERS_nrf54l += $(NRFX_MDK)/nrf54l/nrf54l15/nrf54l15_types.h
NRFX_HEADERS_nrf54l += $(NRFX_MDK)/nrf54l/nrf54l15/nrf54l15_global.h
NRFX_HEADERS_nrf54l += $(NRFX_MDK)/nrf54l/nrf54l15/nrf54l15_application.h
NRFX_HEADERS_nrf54l += $(NRFX_MDK)/nrf54l/nrf54l15/nrf54l15_application_peripherals.h

# The sparse checkout always contains the headers of all CPU families, so that
# switching between CPU families does not require fetching the package again.
NRFX_SPARSE_PATHS = $(NRFX_HEADERS_nrf51) $(NRFX_HEADERS_nrf52) $(NRFX_HEADERS_nrf53) \
                    $(NRFX_HEADERS_nrf9160) $(NRFX_HEADERS_nrf54l)

# A full checkout contains the vendor headers as well. If one is already
# present, keep it instead of replacing it with a sparse checkout.
# It is present when `nrfx.sparse` exists but is empty.
ifneq (,$(wildcard $(PKGDIRBASE)/nrfx.sparse))
  ifeq (,$(strip $(file <$(PKGDIRBASE)/nrfx.sparse)))
    NRFX_FULL_CHECKOUT_PRESENT = 1
  endif
endif

# The sparse paths have to be set before calling `pkg/pkg.mk`
ifeq (,$(filter nrfx_full,$(USEMODULE))$(NRFX_FULL_CHECKOUT_PRESENT))
  PKG_SPARSE_PATHS = $(NRFX_SPARSE_PATHS)
endif

include $(RIOTBASE)/pkg/pkg.mk

# With nrfx 3.x, the vendor headers were copied to a `vendor` folder. External
# applications may still include them with this path: generate headers there
# which include the new ones. These headers are deprecated, they will be removed
# after the 2027.07 release.
VENDOR_FOLDER = $(PKG_BUILD_DIR)/vendor
NRFX_MDK_HEADERS = $(patsubst $(NRFX_MDK)/%,%,$(NRFX_HEADERS_$(CPU_FAM)))
NRFX_VENDOR_HEADERS = $(addprefix $(VENDOR_FOLDER)/,$(notdir $(NRFX_MDK_HEADERS)))

$(PKG_PREPARED): $(NRFX_VENDOR_HEADERS)

$(VENDOR_FOLDER)/%.h: NEW_PATH = $(filter %/$*.h,$(NRFX_MDK_HEADERS))
$(VENDOR_FOLDER)/%.h: $(PKG_DIR)/Makefile
	$(Q)mkdir -p $(VENDOR_FOLDER)
	$(Q)echo '#pragma message "vendor/$*.h is deprecated (removal after 2027.07), include $(NEW_PATH) instead"' > $@
	$(Q)echo '#include "$(NEW_PATH)"' >> $@

all:
