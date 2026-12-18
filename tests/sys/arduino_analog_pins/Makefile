BOARD ?= arduino-zero

include ../Makefile.sys_common

USEMODULE += arduino

# Don't use periph_i2c and periph_spi since their init at startup claims the
# I2C and SPI pins, which are often analog pins as well (e.g. A4/A5 as SDA/SCL).
FEATURES_BLACKLIST += periph_i2c
FEATURES_BLACKLIST += periph_spi

FEATURES_REQUIRED += arduino_analog
FEATURES_REQUIRED += periph_adc

include $(RIOTBASE)/Makefile.include
