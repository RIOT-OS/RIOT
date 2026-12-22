/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @ingroup     drivers_periph_uart
 * @{
 *
 * @file
 * @brief       Low-level UART driver implementation for the eUSCI_A peripheral
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <assert.h>
#include <stddef.h>

#include "compiler_hints.h"
#include "cpu.h"
#include "irq.h"
#include "macros/math.h"
#include "periph/gpio.h"
#include "periph/uart.h"
#include "periph_conf.h"
#include "periph_cpu.h"

#define ENABLE_DEBUG 0
#include "debug.h"

static_assert(offsetof(msp430_eusci_a_t, BRW) == 0x06, "UCAxBRW offset wrong");
static_assert(offsetof(msp430_eusci_a_t, IE) == 0x1a, "UCAxIE offset wrong");
static_assert(offsetof(msp430_eusci_a_t, IV) == 0x1e, "UCAxIV offset wrong");

static uart_isr_ctx_t _isr_ctx[UART_NUMOF];

/* Bitmask of UARTs currently holding a reference to the submain clock */
static uint8_t _clock_acquired;

/* When the submain clock is turned off in low power mode, the eUSCI requests
 * it on the start edge of an incoming byte. But waking up the DCO takes too
 * long to sample the first bits correctly at higher symbol rates. Hence, keep
 * the submain clock running while RX is enabled. */
static void _rx_clock_acquire(uart_t uart)
{
    if (_isr_ctx[uart].rx_cb && !(_clock_acquired & (1U << uart))) {
        _clock_acquired |= 1U << uart;
        msp430_clock_acquire(MSP430_CLOCK_SUBMAIN);
    }
}

static void _rx_clock_release(uart_t uart)
{
    if (_clock_acquired & (1U << uart)) {
        _clock_acquired &= ~(1U << uart);
        msp430_clock_release(MSP430_CLOCK_SUBMAIN);
    }
}

/**
 * @brief   Entry of the table to look up the UCBRSx setting from the
 *          fractional part of the clock divider
 */
typedef struct {
    uint16_t frac;      /**< fractional part, scaled by 10000 */
    uint8_t ucbrs;      /**< UCBRSx value to use */
} ucbrs_entry_t;

/* Table 30-4 of the MSP430FR58xx, MSP430FR59xx, and MSP430FR6xx Family User's
 * Guide (SLAU367) */
static const ucbrs_entry_t _ucbrs_table[] = {
    { 529, 0x01 }, { 715, 0x02 }, { 835, 0x04 }, { 1001, 0x08 },
    { 1252, 0x10 }, { 1430, 0x20 }, { 1670, 0x11 }, { 2147, 0x21 },
    { 2224, 0x22 }, { 2503, 0x44 }, { 3000, 0x25 }, { 3335, 0x49 },
    { 3575, 0x4a }, { 3753, 0x52 }, { 4003, 0x92 }, { 4286, 0x53 },
    { 4378, 0x55 }, { 5002, 0xaa }, { 5715, 0x6b }, { 6003, 0xad },
    { 6254, 0xb5 }, { 6432, 0xb6 }, { 6667, 0xd6 }, { 7001, 0xb7 },
    { 7147, 0xbb }, { 7503, 0xdd }, { 7861, 0xed }, { 8004, 0xee },
    { 8333, 0xbf }, { 8464, 0xdf }, { 8572, 0xef }, { 8751, 0xf7 },
    { 9004, 0xfb }, { 9170, 0xfd }, { 9288, 0xfe },
};

static uint8_t _ucbrs(uint16_t frac)
{
    uint8_t result = 0;

    for (unsigned i = 0; i < ARRAY_SIZE(_ucbrs_table); i++) {
        if (_ucbrs_table[i].frac > frac) {
            break;
        }
        result = _ucbrs_table[i].ucbrs;
    }
    return result;
}

static void _set_baudrate(msp430_eusci_a_t *dev, uint32_t clk, uint32_t baudrate)
{
    /* N = clk / baudrate. The integer part is computed directly, the
     * fractional part scaled by 10000 */
    uint32_t n_int = clk / baudrate;
    uint32_t rem = clk % baudrate;
    uint16_t n_frac;

    if (baudrate <= UINT32_MAX / 10000) {
        n_frac = (rem * 10000) / baudrate;
    }
    else {
        /* avoid overflow at the cost of precision for very high baudrates */
        n_frac = ((rem >> 4) * 10000) / (baudrate >> 4);
    }
    uint16_t mctlw = (uint16_t)_ucbrs(n_frac) << 8;

    if (n_int >= 16) {
        /* oversampling mode: UCBRx = INT(N / 16),
         * UCBRFx = INT(((N / 16) - INT(N / 16)) * 16) = INT(N) % 16 */
        dev->BRW = n_int / 16;
        mctlw |= ((n_int % 16) << 4) | UCOS16;
    }
    else {
        dev->BRW = n_int;
    }

    dev->MCTLW = mctlw;
}

void uart_init_pins(uart_t uart)
{
    assume((unsigned)uart < UART_NUMOF);
    const uart_conf_t *conf = &uart_config[uart];

    gpio_set(conf->txd);
    gpio_init(conf->txd, GPIO_OUT);
    msp430_gpio_set_function(conf->txd, conf->func);

    if (_isr_ctx[uart].rx_cb) {
        gpio_init(conf->rxd, GPIO_IN);
        msp430_gpio_set_function(conf->rxd, conf->func);
    }
}

void uart_deinit_pins(uart_t uart)
{
    assume((unsigned)uart < UART_NUMOF);
    const uart_conf_t *conf = &uart_config[uart];

    gpio_init(conf->txd, GPIO_IN);
    gpio_init(conf->rxd, GPIO_IN);
}

int uart_init(uart_t uart, uint32_t baudrate, uart_rx_cb_t rx_cb, void *arg)
{
    assume((unsigned)uart < UART_NUMOF);
    static_assert(UART_NUMOF <= 8, "_clock_acquired is too small");
    msp430_eusci_a_t *dev = uart_config[uart].dev;

    /* drop the clock reference of a previous initialization (if any) */
    _rx_clock_release(uart);

    _isr_ctx[uart] = (uart_isr_ctx_t){
        .rx_cb = rx_cb,
        .arg = arg,
    };

    /* put device in reset state and select the submain clock */
    dev->CTLW0 = UCSWRST;
    dev->CTLW0 = UCSWRST | UCSSEL__SMCLK;
    _set_baudrate(dev, msp430_submain_clock_freq(), baudrate);

    uart_init_pins(uart);

    /* release from reset, this also resets IE */
    dev->CTLW0 &= ~UCSWRST;

    if (rx_cb) {
        _rx_clock_acquire(uart);
        dev->IE = UCRXIE;
    }

    return 0;
}

void uart_write(uart_t uart, const uint8_t *data, size_t len)
{
    assume((unsigned)uart < UART_NUMOF);
    msp430_eusci_a_t *dev = uart_config[uart].dev;

    while (len--) {
        while (!(dev->IFG & UCTXIFG)) {}
        dev->TXBUF = *data++;
    }

    while (dev->STATW & UCBUSY) {
        /* busy wait for completion, so that no chars are lost when e.g.
         * entering a low power mode or powering off the UART */
    }
}

void uart_poweron(uart_t uart)
{
    assume((unsigned)uart < UART_NUMOF);
    msp430_eusci_a_t *dev = uart_config[uart].dev;

    dev->CTLW0 &= ~UCSWRST;
    if (_isr_ctx[uart].rx_cb) {
        _rx_clock_acquire(uart);
        dev->IE = UCRXIE;
    }
}

void uart_poweroff(uart_t uart)
{
    assume((unsigned)uart < UART_NUMOF);
    msp430_eusci_a_t *dev = uart_config[uart].dev;

    dev->CTLW0 |= UCSWRST;
    _rx_clock_release(uart);
}

static void uart_rx_isr(uart_t uart)
{
    assume((unsigned)uart < UART_NUMOF);
    msp430_eusci_a_t *dev = uart_config[uart].dev;

    /* reading STATW before RXBUF, as reading RXBUF clears the error flags */
    uint16_t stat = dev->STATW;
    uint8_t data = dev->RXBUF;

    if (stat & UCRXERR) {
        DEBUG("[uart@%u] Error: %04x\n", (unsigned)uart, (unsigned)stat);
    }
    else {
        _isr_ctx[uart].rx_cb(_isr_ctx[uart].arg, data);
    }
}

#ifdef UART0_RX_ISR
ISR(UART0_RX_ISR, isr_uart0)
{
    __enter_isr();
    uart_rx_isr(0);
    __exit_isr();
}
#endif

#ifdef UART1_RX_ISR
ISR(UART1_RX_ISR, isr_uart1)
{
    __enter_isr();
    uart_rx_isr(1);
    __exit_isr();
}
#endif
