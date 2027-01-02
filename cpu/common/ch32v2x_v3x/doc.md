@defgroup   cpu_common_ch32v2x_v3x WCH CH32F/V2x and CH32F/V3x
@ingroup    cpu_common
@brief      Shared peripheral implementation for CH32 families

### I2C master

The polling driver supports 7-bit and 10-bit device addresses. Select
`I2C_SPEED_LOW` (10 kHz), `I2C_SPEED_NORMAL` (100 kHz) or `I2C_SPEED_FAST`
(400 kHz) per bus in the board's `i2c_config`. The two bus lines require
external pull-ups.

Writes support `I2C_NOSTOP` followed by a repeated START or a continuation
write with `I2C_NOSTART`. Reads always send START and STOP; passing either
flag to a read returns `-EOPNOTSUPP`. The common register helpers support
8-bit and 16-bit register addresses (`I2C_REG16`).
