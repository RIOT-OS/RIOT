@defgroup   cpu_ch32v20x WCH CH32V20x
@ingroup    cpu
@brief      WCH CH32V203 (QingKe V4B) and CH32V208 (QingKe V4C) microcontrollers

Set `CPU = ch32v20x` and use the lowercase part number as `CPU_MODEL`
(e.g. `ch32v203c8t6`). Both cores use RV32IMAC. Clock setup, timers and
UARTs are shared with CH32V30x; the board selects its available peripherals.

| Model | WCH variant | Flash | SRAM | Typical HSE |
|-------|-------------|-------|------|-------------|
| CH32V203F6/G6/K6/C6 | D6 | 32 KiB | 10 KiB | 8 MHz |
| CH32V203F8/G8/K8/C8 | D6 | 64 KiB | 20 KiB | 8 MHz |
| CH32V203RB | D8 | 160 KiB | 32 KiB | 32 MHz |
| CH32V208GB/CB/RB/WB | D8W | 160 KiB | 32 KiB | 32 MHz |

For D8 and D8W the linker defaults follow the
[WCH linker script](https://github.com/openwch/ch32v20x/blob/b375bbbc7dfe8642d6fb7c17e6d3207ee1c3c9c1/EVT/EXAM/SRC/Ld/Link.ld).
For a different memory split, set both `ROM_LEN` and `RAM_LEN` to match
the chip's option bytes (144K/48K or 128K/64K). The linker does not change
the option bytes. Set `CONFIG_CLOCK_HSE` to the actual crystal frequency;
the shared clock driver accounts for the D8/D8W PLL input divider.

The device and peripheral headers in `include/vendor` come from the
[WCH CH32V20x SDK](https://github.com/openwch/ch32v20x/tree/b375bbbc7dfe8642d6fb7c17e6d3207ee1c3c9c1/EVT/EXAM/SRC/Peripheral/inc).
As on CH32V30x, RIOT supplies `core_riscv.h`, `system_ch32v20x.h` and
`ch32v20x_conf.h` to use its own startup code and PFIC driver.
