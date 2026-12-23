MODULE = periph

# All supported MSP430 families use special serial IP block that implements
# various serial bus interfaces using the same hardware block. For the
# MSP430 x1xx family, the block is called USART. For the MSP430 F2xx/G2xx
# family it is the (incompatible) USCI. For the MSP430 FR5xx/FR6xx family it is
# the (again incompatible) eUSCI.
ifeq (msp430_x1xx,$(CPU_FAM))
  SERIAL_IP_BLOCK := usart
endif
ifeq (msp430_f2xx_g2xx,$(CPU_FAM))
  SERIAL_IP_BLOCK := usci
endif
ifeq (msp430_fr5xx_fr6xx,$(CPU_FAM))
  SERIAL_IP_BLOCK := eusci
endif

SRC += $(wildcard $(SERIAL_IP_BLOCK).c)

# select family specific peripheral drivers.
ifneq (,$(filter periph_uart,$(USEMODULE)))
  SRC += uart_$(SERIAL_IP_BLOCK).c
endif

ifneq (,$(filter periph_spi,$(USEMODULE)))
  SRC += spi_$(SERIAL_IP_BLOCK).c
endif

# The MSP430 FR5xx/FR6xx family has an incompatible GPIO peripheral
ifeq (msp430_fr5xx_fr6xx,$(CPU_FAM))
  SUBMODULES_NO_SRC += gpio.c gpio_ll.c gpio_ll_irq.c
  ifneq (,$(filter periph_gpio,$(USEMODULE)))
    SRC += gpio_fr.c
  endif
  ifneq (,$(filter periph_gpio_ll,$(USEMODULE)))
    SRC += gpio_ll_fr.c
  endif
  # The IRQ implementation is shared by periph_gpio_irq and periph_gpio_ll_irq
  ifneq (,$(filter periph_gpio_irq periph_gpio_ll_irq,$(USEMODULE)))
    SRC += gpio_ll_irq_fr.c
  endif
endif

include $(RIOTMAKE)/periph.mk
