@defgroup   boards_yd-ch32v307vct6 YD-CH32V307VCT6
@ingroup    boards
@brief      YD-CH32V307VCT6 evaluation board

The board uses a WCH CH32V307VCT6 with a QingKe V4F core. The default
memory layout assumes 256 KiB of flash and 64 KiB of SRAM.

### LEDs and buttons

| RIOT name | Board label | Pin | Active level |
|-----------|-------------|-----|--------------|
| LED0 | LED1 (red) | PA15 | High |
| LED1 | LED2 (green) | PB4 | High |
| BTN0 | USB | PB3 | Low (internal pull-up) |

The [board schematic](https://github.com/yym36100/RISC-V_CH32V307VCT6/blob/main/YD-CH32V307VCT6-SCH.pdf)
shows that BOOT0 and RST use dedicated inputs, not GPIOs.

With `periph_gpio_irq`, use `GPIO_FALLING` for a USB button press, `GPIO_RISING` for
release or `GPIO_BOTH` for both. Pins with the same number share an EXTI line:
disable the interrupt on PB3 before assigning EXTI3 to another port.

To test the USB button with the GPIO shell, run:

    make -C tests/periph/gpio BOARD=yd-ch32v307vct6 flash term

Enter `init_int 1 3 0 1` to report button presses. Use `enable_int 1 3 0` to
disable the interrupt and `enable_int 1 3 1` to enable it again.

### Clock configuration

The defaults in `include/periph_conf.h` select the external 8 MHz crystal
(`CONFIG_CLOCK_HSE`) without the PLL. Set `CONFIG_BOARD_HAS_HSE` to 0 to use
the internal 8 MHz oscillator instead. If the crystal fails to start, the
driver falls back to HSI only when the oscillator frequencies match.

Set `CLOCK_CORECLOCK` to the desired frequency in Hz, e.g. `MHZ(96)`.
With an 8 MHz input, the CH32V307 supports direct 8 MHz operation or PLL
frequencies of 24 through 128 MHz in 8 MHz steps, plus 52 and 144 MHz.
AHB and APB2 run at the core frequency. APB1 runs at half that frequency
when the PLL is used, otherwise at the core frequency.

### General-purpose timers

`TIMER_DEV(0)` through `TIMER_DEV(3)` map to TIM2 through TIM5, respectively.
`TIMER_DEV(4)` uses TIM1 on APB2 with its dedicated capture/compare interrupt.
Each timer has a 16-bit counter and four one-shot compare channels (0–3).
The channels share the counter and do not require GPIO pins.

At 1 MHz the counter wraps every 65.536 ms. For longer delays use
`ZTIMER_USEC`, which uses TIM2 by default. To test the timers directly:

    make -C tests/periph/timer BOARD=yd-ch32v307vct6 flash term

### I2C

| RIOT device | Peripheral | SCL | SDA | Default speed |
|-------------|------------|-----|-----|---------------|
| I2C_DEV(0) | I2C1 | PB6 | PB7 | 100 kHz |
| I2C_DEV(1) | I2C2 | PB10 | PB11 | 100 kHz |

Use external pull-ups to 3.3 V on I2C1. Set `.remap = 1` in its
`i2c_config` entry to move SCL/SDA to PB8/PB9.

I2C2 connects to the FT24C32A EEPROM (U3, 7-bit address `0x50`) and has
5.1 kΩ pull-ups on the schematic. It shares PB10/PB11 with USART3. Set
`CONFIG_BOARD_I2C2=0` when using USART3 alongside I2C1.

To check the EEPROM without writing to it, run:

    make -C tests/periph/i2c BOARD=yd-ch32v307vct6 flash term

Then enter these shell commands. The final argument `2` selects 16-bit
register addressing:

    i2c_scan 1
    i2c_acquire 1
    i2c_read_regs 1 0x50 0 4 2
    i2c_release 1

### SPI

| RIOT device | Peripheral | SCK | MISO | MOSI |
|-------------|------------|-----|------|------|
| SPI_DEV(0) | SPI1 | PA5 | PA6 | PA7 |
| SPI_DEV(1) | SPI2 | PB13 | PB14 | PB15 |
| SPI_DEV(2) | SPI3 (optional) | PC10 | PC11 | PC12 |

The schematic connects the W25Q flash footprint (U4) to SPI1 with CS on
PA2, also used by USART2 TX. If the flash is fitted, keep PA2 high when
using other SPI1 devices. Chip selects are software-controlled GPIOs.

Set `CONFIG_BOARD_SPI3=1` to enable SPI3. Remove the microSD card first:
the remapped SPI3 pins are wired to the card socket. The default SPI3
mapping and the alternate SPI1 mapping both use PB3/PB4/PB5, conflicting
with the USB button and green LED.

To test SPI2, disconnect other SPI2 devices, connect PB14 to PB15 and run:

    make -C tests/periph/spi BOARD=yd-ch32v307vct6 flash term

Enter `init 1 0 2 1 12` (SPI2, mode 0, nominal 1 MHz, CS on PB12), then
`send hello`. The received bytes should match the sent bytes.

### UART

| RIOT device | Peripheral | TX | RX | Bus |
|-------------|------------|----|----|-----|
| UART_DEV(0) | USART1 (default console) | PA9 | PA10 | APB2 |
| UART_DEV(1) | USART2 | PA2 | PA3 | APB1 |
| UART_DEV(2) | USART3 | PB10 | PB11 | APB1 |

The `remap` field in `uart_config` is the AFIO mapping number, not a
register mask. All three ports use the default mapping (`0`). To move
USART1 to PB15 (TX) and PA8 (RX), set `.remap = 2`, `.tx_port = GPIOB`,
`.tx_pin = 15`, `.rx_port = GPIOA` and `.rx_pin = 8` together.

For the console, connect a 3.3 V USB-to-UART adapter's RX to PA9, TX to
PA10 and GND to GND. The default settings are 115200 baud, 8N1.

To run the UART loopback test, connect PA2 to PA3, flash the test application
and enter `test 1` in the shell. For USART3, connect PB10 to PB11 and use
`test 2` instead.

    make -C tests/periph/uart BOARD=yd-ch32v307vct6 flash term

### Building and flashing

Build and flash the minimal application with a WCH-Link in RISC-V mode
and [wlink](https://github.com/ch32-rs/wlink):

    make -C tests/minimal BOARD=yd-ch32v307vct6 flash

The image is linked at the boot alias (0x00000000) and programmed at the
physical flash address (0x08000000).

Photo and detailed information:
https://github.com/yym36100/RISC-V_CH32V307VCT6
