@defgroup   boards_yd-ch32v307vct6 YD-CH32V307VCT6
@ingroup    boards
@brief      YD-CH32V307VCT6 evaluation board

The board uses a WCH CH32V307VCT6 with a QingKe V4F core. The default
memory layout assumes 256 KiB of flash and 64 KiB of SRAM. The CPU runs
on the internal 8 MHz oscillator.

Build and flash the minimal application with a WCH-Link in RISC-V mode
and [wlink](https://github.com/ch32-rs/wlink):

    make -C tests/minimal BOARD=yd-ch32v307vct6 flash

The image is linked at the boot alias (0x00000000) and programmed at the
physical flash address (0x08000000).

Photo and detailed information:
https://github.com/yym36100/RISC-V_CH32V307VCT6
