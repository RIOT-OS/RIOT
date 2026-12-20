MODULE = nrf5x_common_periph

# The nRF54L family uses dedicated GPIO, SPI and RTT (GRTC based) driver
# implementations, located in cpu/nrf54l/periph. The gpio.c and rtt.c sources
# of this directory must therefore not be built for it. The UART driver is
# shared (see uart.c).
ifeq (nrf54l,$(CPU_FAM))
  SUBMODULES_NO_SRC += gpio.c rtt.c
endif

# Select the specific implementation for `periph_i2c`
ifneq (,$(filter periph_i2c,$(USEMODULE)))
  ifneq (,$(filter $(CPU_FAM),nrf52 nrf53 nrf9160))
    SRC += i2c_nrf52_nrf9160.c
  endif
endif

# Select the specific implementation for `periph_pwm`
# nRF51 has its own PWM driver variant in its periph driver folder
ifneq (,$(filter periph_pwm,$(USEMODULE)))
  ifneq (,$(filter $(CPU_FAM),nrf52 nrf53 nrf54l nrf9160))
    SRC += pwm_nrfxx.c
  endif
endif

# Select the specific implementation for `periph_spi`
ifneq (,$(filter periph_spi,$(USEMODULE)))
  ifneq (,$(filter $(CPU_FAM),nrf52 nrf53 nrf9160))
    SRC += spi_nrf52_nrf9160.c
  endif
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTMAKE)/periph.mk
