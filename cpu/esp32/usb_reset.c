/*
 * SPDX-FileCopyrightText: 2023 Benjamin Valentin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_esp32
 * @{
 *
 * @file
 * @brief       Trigger reset to the bootloader stored in the internal boot ROM
 *              memory.
 *
 *              This will start the USB/UART bootloader.
 *
 * @author      Benjamin Valentin <benpicco@googlemail.com>
 * @author      Gunar Schorcht <gunar@schorcht.net>
 *
 * @}
 */

#include "esp_private/periph_ctrl.h"
#include "esp_rom_sys.h"
#include "hal/usb_wrap_ll.h"
#include "rom/usb/chip_usb_dw_wrapper.h"
#include "rom/usb/usb_persist.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/rtc_cntl_struct.h"
#include "soc/soc_caps.h"
#ifdef CPU_FAM_ESP32S3
#include "soc/usb_dwc_struct.h"
#endif
#if SOC_USB_SERIAL_JTAG_SUPPORTED
#include "soc/usb_serial_jtag_reg.h"
#include "soc/usb_serial_jtag_struct.h"
#endif

#include "periph/pm.h"
#include "timex.h"

#ifndef USB_RESET_DISCONNECT_DELAY_US
/**
 * @brief   Time for which the USB OTG controller is disconnected from the bus
 *          before the USB Serial/JTAG controller is connected (ESP32-S3 only)
 */
#define USB_RESET_DISCONNECT_DELAY_US   (20 * US_PER_MS)
#endif

static void _reconfigure_usb(void)
{
#ifdef CPU_FAM_ESP32S3
    /* Disconnect the USB OTG controller from the bus and wait so that the
     * host detects the disconnect before the USB Serial/JTAG controller is
     * connected to the internal USB transceiver. Otherwise the host doesn't
     * detect a clean disconnect and might detect the re-enumeration only
     * with a delay of up to a few seconds. */
    USB_DWC.dctl_reg.sftdiscon = 1;
    esp_rom_delay_us(USB_RESET_DISCONNECT_DELAY_US);

    /* disable USB OTG controller */
    PERIPH_RCC_ATOMIC() {
        usb_wrap_ll_reset_register();
        usb_wrap_ll_enable_bus_clock(false);
    }

    /* allow USB Serial/JTAG to use the internal USB transceiver */
    RTCCNTL.usb_conf.sw_usb_phy_sel = 0;
    /* control the internal USB transceiver selection via hardware (efuse) */
    RTCCNTL.usb_conf.sw_hw_usb_phy_sel = 0;
    /* don't enable USB transceiver function */
    RTCCNTL.usb_conf.usb_pad_enable = 0;

    /* select internal PHY for USB Serial/JTAG */
    USB_SERIAL_JTAG.conf0.phy_sel = 0;
    /* enable USB pad function */
    USB_SERIAL_JTAG.conf0.usb_pad_enable = 1;
#endif
}

void __attribute__((weak)) usb_board_reset_in_bootloader(void)
{
    /* If we are here, the USB port is not connected to the Serial/JTAG interface.
       We have to re-configure it back to this mode first. */
    _reconfigure_usb();

    chip_usb_set_persist_flags(USBDC_PERSIST_ENA);
    REG_WRITE(RTC_CNTL_OPTION1_REG, RTC_CNTL_FORCE_DOWNLOAD_BOOT);
    pm_reboot();
}
