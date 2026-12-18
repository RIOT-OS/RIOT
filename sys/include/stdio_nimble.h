/*
 * SPDX-FileCopyrightText: 2019 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup     sys_stdio_nimble STDIO over NimBLE
 * @ingroup      sys_stdio
 *
 * @experimental This feature is experimental as some use-cases, such as examples/advanced/twr_aloha, show
 *               unexpected behaviour.
 *
 * @brief        Standard input/output backend using NimBLE.
 *
 * @note         'stdio_read' blocks until at least one character was read.
 *
 * @note         'stdio_write' adds the characters to a buffer in FIFO mode. If
 *               the buffer is full while a client is subscribed to stdout, it
 *               blocks until everything fits, so no output is lost. Without a
 *               subscribed client, the buffer keeps its content and characters
 *               that do not fit are dropped, so that output never blocks
 *               forever. 'stdio_write' may be called from any context, but in
 *               interrupt context, with interrupts disabled and from the NimBLE
 *               host thread it never blocks and drops what does not fit.
 *
 * @warning      Since 'stdio_write' may block (and thus switch context) deep
 *               inside 'printf', threads that print need
 *               @ref THREAD_EXTRA_STACKSIZE_PRINTF.
 *
 * This module uses NimBLE for stdio. The bluetooth characteristic for
 * stdin is writable and the characteristic for stdout uses the indicate
 * mechanism to publish the system's output to a connected device. Data is
 * sent out asynchronously by the NimBLE host thread, one indication at a time.
 * Each indication carries at most ATT_MTU - 3 bytes, so clients should request
 * a larger MTU for better throughput.
 *
 * To use this module, add
 * ```
 * USEMODULE += stdio_nimble
 * ```
 * to your makefile.
 *
 * You can change the default buffer sizes by adding
 * ```
 * CFLAGS += -DCONFIG_STDIO_NIMBLE_STDIN_BUFSIZE=1024
 * CFLAGS += -DCONFIG_STDIO_NIMBLE_STDOUT_BUFSIZE=2048
 * ```
 * to your makefile.
 *
 * **NOTE:** These values must be a power of two!
 *
 * By default, stdin and stdout buffers are not cleared on a connect event.
 * To discard the buffer content add the following line to your makefile:
 * ```
 * CFLAGS += -DCONFIG_STDIO_NIMBLE_CLEAR_BUFFER_ON_CONNECT=1
 * ```
 *
 * For automatic bluetooth advertising a module is provided: *nimble_autoadv*.
 * It will take care of enabling advertising on disconnect events and
 * disabling advertising on connect events. It can be enabled by adding
 * ```
 * USEMODULE += nimble_autoadv
 * ```
 * to your makefile.
 *
 * The advertised device name can then optionally be configured with
 * ```
 * CFLAGS += -DCONFIG_NIMBLE_AUTOADV_DEVICE_NAME='"Riot OS device"'
 * ```
 * Otherwise the device will appear as "*RIOT OS device*".
 *
 * ## Instructions to connect to the bluetooth shell via ble-serial
 *
 * ### Configure and compile shell app
 * This example is for the `nrf52840dongle` target in `tests/sys/shell`, other
 * targets that are supported by NimBLE can be used similarly.
 *
 * Add following to Makefile:
 * ```
 * BOARD = nrf52840dongle
 * USEMODULE += nimble_autoadv
 * USEMODULE += stdio_nimble
 * ```
 *
 * **NOTE:** You can also have a look at `tests/sys/shell_ble`, which is already
 * set up for NimBLE.
 *
 * ### Flash
 *
 * ```
 * $ make -C tests/sys/shell -j clean all flash
 * ```
 *
 * ### Install the ble-serial tool
 *
 * ```
 * $ pip install ble-serial
 * ```
 *
 * ### Scan for your device
 * To connect to the device, you have to find out the BLE address. For this
 * example, the device name is `Riot OS device`. For the `tests/sys/shell_ble`
 * test, the device name is `tests/sys/shell_ble`.
 * When you get an `ble-scan: command not found` error you can also run
 * `python -m ble_serial.scan` instead.
 *
 * **NOTE:** Windows and Linux use MAC addresses instead of the UUIDs.
 *
 * ```
 * $ ble-scan
 * Started BLE scan
 *
 * 6BE8174C-A0F8-4479-AFA6-9828372CAFE9 (RSSI=-40): Riot OS device
 * A2862DCB-D382-4C0B-95BF-FA9A961F8D88 (RSSI=-48): Unknown
 * F2C75C08-7DD7-4F43-BEF0-151C92068FE5 (RSSI=-66): Unknown
 * 69400683-FBE5-4B45-8CFE-98594076E5F4 (RSSI=-89): Unknown
 * ```
 *
 * ### Discover characteristics (check the one advertised by the gatt server stdin/stdout)
 * ```
 * $ ble-scan -d 6BE8174C-A0F8-4479-AFA6-9828372CAFE9
 * Started deep scan of 6BE8174C-A0F8-4479-AFA6-9828372CAFE9
 *
 * SERVICE e6d54866-0292-4779-b8f8-c52bbec91e71 (Handle: 10): Unknown
 *      CHARACTERISTIC 35f28386-3070-4f3b-ba38-27507e991762 (Handle: 11): Unknown ['indicate']
 *          DESCRIPTOR 00002902-0000-1000-8000-00805f9b34fb (Handle: 13): Client Characteristic
 * Configuration
 *      CHARACTERISTIC ccdd113f-40d5-4d68-86ac-a728dd82f4aa (Handle: 14): Unknown ['write']
 *
 * Completed deep scan of 6BE8174C-A0F8-4479-AFA6-9828372CAFE9
 * ```
 *
 * ### Create a virtual port and mount it on /tmp/dev_riot_ble
 *
 * **NOTE:** for older versions (`<=2.8.0`) of `ble-serial`, the command line option
 * `--write-with-response` is unsupported and has to be removed!
 *
 * ```
 * $ ble-serial -d 6BE8174C-A0F8-4479-AFA6-9828372CAFE9 -p /tmp/dev_riot_ble
 * --write-uuid ccdd113f-40d5-4d68-86ac-a728dd82f4aa
 * --read-uuid 35f28386-3070-4f3b-ba38-27507e991762 --write-with-response
 *
 * 17:44:18.765 | INFO | linux_pty.py: Slave created on /tmp/dev_riot_ble -> /dev/ttys006
 * 17:44:18.766 | INFO | ble_interface.py: Receiver set up
 * 17:44:18.766 | INFO | ble_interface.py: Trying to connect with 6BE8174C-A0F8-4479-AFA6-
 * 9828372CAFE9
 * 17:44:19.861 | INFO | ble_interface.py: Device 6BE8174C-A0F8-4479-AFA6-9828372CAFE9 connected
 * 17:44:19.862 | INFO | ble_interface.py: Found write characteristic ccdd113f-40d5-4d68-86ac-
 * a728dd82f4aa (H. 14)
 * 17:44:19.862 | INFO | ble_interface.py: Found notify characteristic 35f28386-3070-4f3b-ba38-
 * 27507e991762 (H. 11)
 * 17:44:19.883 | INFO | main.py: Running main loop!
 * ```
 *
 * ### Open the virtual com port (the port name is from the logs in previous steps)
 * ```
 * $ picocom -q -b 115200 --imap lfcrlf /tmp/dev_riot_ble
 * > ps
 *     pid | state    Q | pri
 *       1 | running  Q |   7
 *       2 | bl anyfl _ |   5
 *       3 | bl anyfl _ |   0
 * >
 * ```
 *
 * ## Debugging
 *
 * The `stdio_nimble` module provides a pseudomodule for debugging called `stdio_nimble_debug`.
 * It can be used by adding the following line to the Makefile:
 * ```make
 * USEMODULE += stdio_nimble_debug
 * ```
 *
 * The debug module adds `stdio_uart`, so `stdio_dispatch` mirrors the console
 * to the `stdio` UART: all output is written to the UART as well, and input
 * from the UART is accepted alongside the input via BLE. In addition, BLE GAP
 * events such as `BLE_GAP_EVENT_CONNECT` and `BLE_GAP_EVENT_SUBSCRIBE` are
 * printed to the UART only, which can be used to debug the establishing of a
 * BLE connection.
 *
 * On most boards, the `stdio` UART is `UART(0)`. For example for the Nordic Semiconductor
 * nRF52840DK development board, this is the UART connected to the built-in J-Link
 * programmer and can be used with the `make term` target.
 *
 * **NOTE:** The UART output is synchronous, which slows down every thread that
 * prints. The events are formatted with `vsnprintf` in the NimBLE host thread,
 * which therefore might require more stack.
 *
 * @{
 * @file
 *
 * @author      Hendrik van Essen <hendrik.ve@fu-berlin.de>
 */

#include "stdio_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Whether to clear the buffers when establishing a new connection or
 *        not. Defaults to false.
 */
#ifndef CONFIG_STDIO_NIMBLE_CLEAR_BUFFER_ON_CONNECT
#  define CONFIG_STDIO_NIMBLE_CLEAR_BUFFER_ON_CONNECT 0
#endif

/**
 * @brief Size of buffer for stdin in bytes
 *
 * @note Must be a power of two!
 */
#ifndef CONFIG_STDIO_NIMBLE_STDIN_BUFSIZE
#  define CONFIG_STDIO_NIMBLE_STDIN_BUFSIZE 1024
#endif

/**
 * @brief Size of buffer for stdout in bytes
 *
 * @note Must be a power of two!
 */
#ifndef CONFIG_STDIO_NIMBLE_STDOUT_BUFSIZE
#  define CONFIG_STDIO_NIMBLE_STDOUT_BUFSIZE 2048
#endif

/**
 * @brief Delay in ms between a client subscribing to stdout and sending the
 *        data buffered until then.
 *
 * Sending is always deferred until NimBLE has answered the subscription
 * request. This adds an extra grace period for clients that need more time
 * before they accept indications.
 */
#ifndef CONFIG_STDIO_NIMBLE_SUBSCRIBE_DELAY_MS
#  define CONFIG_STDIO_NIMBLE_SUBSCRIBE_DELAY_MS 0
#endif

/**
 * @brief Delay in ms before retrying a failed transmission, e.g. when NimBLE
 *        is temporarily out of buffers.
 */
#ifndef CONFIG_STDIO_NIMBLE_RETRY_DELAY_MS
#  define CONFIG_STDIO_NIMBLE_RETRY_DELAY_MS 10
#endif

#ifdef __cplusplus
}
#endif
/** @} */
