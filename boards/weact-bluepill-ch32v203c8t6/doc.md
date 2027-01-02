@defgroup   boards_weact-bluepill-ch32v203c8t6 WeAct BluePill+ CH32V203C8T6
@ingroup    boards
@brief      WeAct Studio BluePill+ with the WCH CH32V203C8T6

This port targets the **CH32V203C8T6** version of the
[WeAct BluePill+ CH32](https://github.com/WeActStudio/WeActStudio.BluePill-Plus-CH32).
It uses the QingKe V4B core, 64 KiB of zero-wait-state flash and 20 KiB of SRAM.
The 8 MHz crystal drives the PLL at a multiplier of 18 for a 144 MHz core
clock. Set `CONFIG_BOARD_HAS_HSE=0` to use the internal 8 MHz oscillator.

### Programming and console

Use a WCH-Link in RISC-V mode with [wlink](https://github.com/ch32-rs/wlink).
Connect SWDIO to PA13, SWCLK to PA14 and GND to GND. Power the board via USB-C.
For the console, connect a 3.3 V USB-to-UART adapter's RX to PA9, TX to PA10
and GND to GND. The default serial settings are 115200 baud, 8N1.

    make -C examples/basic/hello-world BOARD=weact-bluepill-ch32v203c8t6 flash term
    make -C examples/basic/blinky BOARD=weact-bluepill-ch32v203c8t6 flash

### Peripherals

The blue user LED (`LED0`) is on PB2, active high. The user key (`BTN0_PIN`)
is on PA0 with an internal pull-down; a pressed key reads high. GPIO port
numbers start at 0 for A. With `periph_gpio_irq`, use `GPIO_RISING` for a key
press and `GPIO_FALLING` for release. Pins with the same number share an
EXTI line, so only one port per pin number can have an active interrupt.

| RIOT device | Peripheral | TX | RX |
|-------------|------------|----|----|
| UART_DEV(0) | USART1 (console) | PA9 | PA10 |
| UART_DEV(1) | USART2 | PA2 | PA3 |
| UART_DEV(2) | USART3 | PB10 | PB11 |
| UART_DEV(3) | UART4 | PB0 | PB1 |

`TIMER_DEV(0)` through `TIMER_DEV(3)` use TIM2, TIM3, TIM4 and TIM1,
respectively. Each provides four compare channels on a 16-bit counter.
`ZTIMER_USEC` uses TIM2 by default.

### I2C

`I2C_DEV(0)` uses I2C1 at 100 kHz on PB6 (SCL) and PB7 (SDA). Set
`.remap = 1` in its `i2c_config` entry to use PB8/PB9 instead. Connect
external pull-ups to 3.3 V on both lines.

Set `CONFIG_BOARD_I2C2=1` to enable `I2C_DEV(1)` on PB10 (SCL) and PB11
(SDA) at 100 kHz. These pins cannot be used for USART3 at the same time.

To scan the first bus, run the following and enter `i2c_scan 0` in the shell:

    make -C tests/periph/i2c BOARD=weact-bluepill-ch32v203c8t6 flash term

### SPI

| RIOT device | Peripheral | SCK | MISO | MOSI |
|-------------|------------|-----|------|------|
| SPI_DEV(0) | SPI1 | PA5 | PA6 | PA7 |
| SPI_DEV(1) | SPI2 | PB13 | PB14 | PB15 |

Set `.remap = 1` in the SPI1 entry of `spi_config` to use PB3/PB4/PB5.
SPI2 has no alternate mapping. Choose a free GPIO as chip select.

For a loopback test, disconnect other SPI2 devices, connect PB14 to PB15
and run:

    make -C tests/periph/spi BOARD=weact-bluepill-ch32v203c8t6 flash term

Enter `init 1 0 2 1 12` (SPI2, mode 0, nominal 1 MHz, CS on PB12), then
`send hello`. The received bytes should match the sent bytes.
