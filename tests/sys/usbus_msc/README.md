# USBUS Mass Storage Class (MSC) test application

## Overview

This application uses RIOT USBUS device stack to associate a MTD device and
exports it as Mass Storage Class on your host computer.

**Please note:** RIOT doesn't own any USB vendor and product ID. The test
application therefore uses `USB_VID_TESTING=0x1209` as manufacturer ID and
`USB_PID_TESTING=0x7d01` as product ID. Do not use these IDs outside of
test environments! They MUST NOT be used on any device that is redistributed,
sold or manufactured, as they are not unique!

To compile this application with your own vendor and product ID, set the
variables `USB_VID` and `USB_PID` in the makefile or at the command line,
for example

```
USB_VID=1234 USB_PID=5678 BOARD=... make -C tests/pkg/tinyusb_cdc_msc
```

## Usage

Once the application is flashed, the device should start a shell.
By default, all MTD devices are exported at startup
(`CONFIG_USBUS_MSC_AUTO_MTD=1`) and the USB device is attached to your host
computer (`CONFIG_USBUS_AUTO_ATTACH=1`). The MTD devices should appear under
`/dev/sdX` entries for most Linux distributions and `/dev/diskX` for macOS.

To select the exported MTD devices yourself, disable the automatic export:
```
CFLAGS='-DCONFIG_USBUS_MSC_AUTO_MTD=0' BOARD=... make ...
```

In this case, the USB device is attached without any MTD device. From the RIOT
shell, you can list all MTD devices of the board with the command
`add_lun` without arguments
and export one or several of them with the command:
`add_lun <mtd dev>`

Once all the wanted MTD devices are selected, the host has to enumerate the
USB device again with the command:
`usb_reset`

On boards with a separate console, the USB device can also be detached and
attached again with the commands `usb_detach` and `usb_attach`.

On boards with stdio over USB CDC ACM, detaching also stops the console.

If the board does not provide a MTD device, a MTD device can be emulated in RAM
for testing using module `mtd_emulated`:
```
USEMODULE=mtd_emulated BOARD=... make ...
```
The emulated MTD device has by default 64 sectors with 4 pages of 128 bytes
each, the minimum size to be able to create a partition with FAT file system.
These default parameters can be overridden e.g. by `SECTOR_COUNT`,
`PAGES_PER_SECTOR` and `PAGE_SIZE`:
```
CFLAGS='-DSECTOR_COUNT=128' USEMODULE=mtd_emulated BOARD=... make ...
```

**Notes:** Depending on the MTD device and the USB speed, this operation can take some times.

USB operation can be stopped at any time using:
`usb_detach`

## Limitations
There is a few limitations that should be taken into account:
- MTD with less that 512 bytes of memory cannot be used with MSC.
- MTD devices with flashpage size > 4096 need to be implemented and thus, won't work for now.

## TODO
- Add support for MTD devices with flashpage size > 4096
