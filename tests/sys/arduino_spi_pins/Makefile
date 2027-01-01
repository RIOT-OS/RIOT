BOARD ?= nucleo-f411re

include ../Makefile.sys_common

# the sketch waits for the start of the test itself
DISABLE_MODULE += test_utils_interactive_sync

USEMODULE += arduino
# use the console for Serial also if it is not connected to UART_DEV(0)
USEMODULE += arduino_serial_stdio
CFLAGS += -DARDUINO_UART_DEV=UART_UNDEF
# required to wait for the key press that starts the test
USEMODULE += stdin
USEMODULE += stdio_available

# Arduino pins of the SPI bus if they differ from D10 to D12
ifneq (,$(filter arduino-mkr%,$(BOARD)))
  PIN_CS ?= 7
  PIN_MOSI ?= 8
  PIN_MISO ?= 10
else ifneq (,$(filter feather-m0%,$(BOARD)))
  PIN_MOSI ?= 23
  PIN_MISO ?= 22
endif

PIN_CS ?= 10
PIN_MOSI ?= 11
PIN_MISO ?= 12

TEST_ANALOG ?= 1
TEST_PWM ?= 1

# boards that don't have the Arduino pins D11 and D12
BOARDS_UNSUPPORTED += \
  seeedstudio-xiao-esp32c3 \
  seeedstudio-xiao-esp32c6 \
  stm32f4discovery \
  #

CFLAGS += -DPIN_CS=$(PIN_CS)
CFLAGS += -DPIN_MOSI=$(PIN_MOSI)
CFLAGS += -DPIN_MISO=$(PIN_MISO)
CFLAGS += -DTEST_ANALOG=$(TEST_ANALOG)
CFLAGS += -DTEST_PWM=$(TEST_PWM)

FEATURES_REQUIRED += periph_spi
FEATURES_REQUIRED += periph_spi_reconfigure
FEATURES_OPTIONAL += arduino_pwm
# only used to print the GPIOs of the pins
FEATURES_OPTIONAL += periph_gpio_ll

include $(RIOTBASE)/Makefile.include
