/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32fv2x_v3x
 * @brief           CH32V20x and CH32V30x UART driver
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <stdbool.h>

#include "irq.h"
#include "periph/uart.h"
#include "pfic.h"

/* The CH32V20x device header omits the UART4 remap field. */
#ifndef AFIO_PCFR2_USART4_REMAP
#define AFIO_PCFR2_USART4_REMAP     (3U << 16)
#endif

static uart_isr_ctx_t _ctx[UART_NUMOF];

static bool _configure_remap(const uart_conf_t *conf)
{
    unsigned remap = conf->remap;
    uint32_t mask1 = 0;
    uint32_t mask2 = 0;

    if (remap > 3 || (conf->dev == USART2 && remap > 1)) {
        return false;
    }
#if defined(CH32V20x_D6)
    if ((conf->dev == USART2 || conf->dev == USART3) && remap != 0) {
        return false;
    }
#endif
#if defined(CH32V20x_D6) || defined(CH32V20x_D8) || defined(CH32V20x_D8W)
    /* No high USART1 bit or full port D/E mappings on CH32V20x. */
    if ((conf->dev == USART1 && remap > 1) || (conf->dev == USART3 && remap == 3) ||
        (conf->dev == UART4 && remap > 1)) {
        return false;
    }
#endif

    switch ((uintptr_t)conf->dev) {
        case USART1_BASE:
            mask1 = AFIO_PCFR1_USART1_REMAP;
#ifdef AFIO_PCFR2_USART1_REMAP
            /* CH32V30x splits the two USART1 bits between PCFR1 and PCFR2. */
            mask2 = AFIO_PCFR2_USART1_REMAP;
#endif
            break;
        case USART2_BASE:
            mask1 = AFIO_PCFR1_USART2_REMAP;
            break;
        case USART3_BASE:
            mask1 = AFIO_PCFR1_USART3_REMAP;
            break;
        case UART4_BASE:
            mask2 = AFIO_PCFR2_USART4_REMAP;
            break;
#ifdef UART5_BASE
        case UART5_BASE:
            mask2 = AFIO_PCFR2_USART5_REMAP;
            break;
        case UART6_BASE:
            mask2 = AFIO_PCFR2_USART6_REMAP;
            break;
        case UART7_BASE:
            mask2 = AFIO_PCFR2_USART7_REMAP;
            break;
        case UART8_BASE:
            mask2 = AFIO_PCFR2_USART8_REMAP;
            break;
#endif
        default:
            return false;
    }

    unsigned state = irq_disable();
    periph_clk_en(APB2, RCC_AFIOEN);
    if (mask1) {
        AFIO->PCFR1 = (AFIO->PCFR1 & ~mask1) | ((remap << __builtin_ctz(mask1)) & mask1);
    }
    if (mask2) {
        unsigned value = (conf->dev == USART1) ? remap >> 1 : remap;
        AFIO->PCFR2 = (AFIO->PCFR2 & ~mask2) | (value << __builtin_ctz(mask2));
    }
    irq_restore(state);
    return true;
}

/* Each pin occupies four bits in CFGLR (0-7) or CFGHR (8-15). */
static void _init_pin(GPIO_TypeDef *port, unsigned pin, uint32_t mode)
{
    unsigned index = ((uintptr_t)port - GPIOA_BASE) / (GPIOB_BASE - GPIOA_BASE);
    periph_clk_en(APB2, RCC_IOPAEN << index);

    volatile uint32_t *reg = (pin < 8) ? &port->CFGLR : &port->CFGHR;
    unsigned shift = (pin % 8) * 4;
    port->BSHR = 1U << pin;
    *reg = (*reg & ~(0xfU << shift)) | (mode << shift);
}

static void _init_pins(const uart_conf_t *conf, bool rx)
{
    /* TX: alternate function push-pull, 50 MHz. RX: input with pull-up. */
    _init_pin(conf->tx_port, conf->tx_pin, GPIO_CFGLR_CNF0_1 | GPIO_CFGLR_MODE0);
    if (rx) {
        _init_pin(conf->rx_port, conf->rx_pin, GPIO_CFGLR_CNF0_1);
    }
}

static void _isr(unsigned irq)
{
    for (uart_t uart = 0; uart < UART_NUMOF; ++uart) {
        if (uart_config[uart].irqn != irq) {
            continue;
        }
        USART_TypeDef *dev = uart_config[uart].dev;
        /* Reading STATR followed by DATAR also clears overrun and RX errors. */
        uint16_t status = dev->STATR;
        if (!(status & (USART_STATR_RXNE | USART_STATR_ORE))) {
            return;
        }
        uint8_t data = dev->DATAR;
        if (!(status & USART_STATR_RXNE) ||
            (status & (USART_STATR_PE | USART_STATR_FE | USART_STATR_NE))) {
            return;
        }
#ifdef MODULE_PERIPH_UART_MODECFG
        /* In 7E/7O mode bit 7 contains parity, not payload. */
        if ((dev->CTLR1 & (USART_CTLR1_M | USART_CTLR1_PCE)) == USART_CTLR1_PCE) {
            data &= 0x7f;
        }
#endif
        _ctx[uart].rx_cb(_ctx[uart].arg, data);
        return;
    }
}

static void _enable(uart_t uart)
{
    const uart_conf_t *conf = &uart_config[uart];
    if (_ctx[uart].rx_cb) {
        (void)conf->dev->STATR;
        (void)conf->dev->DATAR;
        pfic_clear_pending(conf->irqn);
        pfic_enable_interrupt(conf->irqn, 0);
    }
    conf->dev->CTLR1 |= USART_CTLR1_UE;
}

int uart_init(uart_t uart, uint32_t baud, uart_rx_cb_t rx_cb, void *arg)
{
    if (uart >= UART_NUMOF) {
        return UART_NODEV;
    }
    const uart_conf_t *conf = &uart_config[uart];
    USART_TypeDef *dev = conf->dev;
    uint32_t clk = periph_apb_clk(conf->bus);
    /* BRR encodes the 16x oversampling divisor in 12.4 fixed point. */
    if (!baud || baud > clk / 16) {
        return UART_NOBAUD;
    }
    uint32_t brr = (clk + baud / 2) / baud;
    if (brr > UINT16_MAX) {
        return UART_NOBAUD;
    }
    if (!_configure_remap(conf)) {
        return UART_NOMODE;
    }

    pfic_disable_interrupt(conf->irqn);
    periph_clk_en(conf->bus, conf->rcc_mask);
    dev->CTLR1 = 0;
    dev->CTLR2 = 0;
    dev->CTLR3 = 0;
    dev->BRR = brr;
    _ctx[uart].rx_cb = rx_cb;
    _ctx[uart].arg = arg;
    dev->CTLR1 = USART_CTLR1_TE | (rx_cb ? USART_CTLR1_RE | USART_CTLR1_RXNEIE : 0);
    _init_pins(conf, rx_cb != NULL);
    if (rx_cb) {
        pfic_set_handler(conf->irqn, _isr);
    }
    _enable(uart);
    return UART_OK;
}

#ifdef MODULE_PERIPH_UART_MODECFG
int uart_mode(uart_t uart, uart_data_bits_t data_bits, uart_parity_t parity,
              uart_stop_bits_t stop_bits)
{
    if (uart >= UART_NUMOF) {
        return UART_NODEV;
    }
    if (stop_bits != UART_STOP_BITS_1 && stop_bits != UART_STOP_BITS_2) {
        return UART_NOMODE;
    }
    /* Both families support 8- and 9-bit words including optional parity. */
    uint16_t mode = 0;
    if (parity == UART_PARITY_EVEN || parity == UART_PARITY_ODD) {
        mode = USART_CTLR1_PCE | (parity == UART_PARITY_ODD ? USART_CTLR1_PS : 0);
        if (data_bits == UART_DATA_BITS_8) {
            mode |= USART_CTLR1_M;
        }
        else if (data_bits != UART_DATA_BITS_7) {
            return UART_NOMODE;
        }
    }
    else if (parity != UART_PARITY_NONE || data_bits != UART_DATA_BITS_8) {
        return UART_NOMODE;
    }

    USART_TypeDef *dev = uart_config[uart].dev;
    uint16_t ctlr1 = dev->CTLR1;
    dev->CTLR1 = ctlr1 & ~USART_CTLR1_UE;
    dev->CTLR2 = (stop_bits == UART_STOP_BITS_2) ? USART_CTLR2_STOP_1 : 0;
    dev->CTLR1 = (ctlr1 & ~(USART_CTLR1_M | USART_CTLR1_PCE | USART_CTLR1_PS)) | mode;
    return UART_OK;
}
#endif

void uart_write(uart_t uart, const uint8_t *data, size_t len)
{
    USART_TypeDef *dev = uart_config[uart].dev;
    for (size_t i = 0; i < len; ++i) {
        while (!(dev->STATR & USART_STATR_TXE)) {}
        dev->DATAR = data[i];
    }
    /* Do not truncate the last stop bit if the caller powers down immediately. */
    while (len && !(dev->STATR & USART_STATR_TC)) {}
}

void uart_poweron(uart_t uart)
{
    const uart_conf_t *conf = &uart_config[uart];
    periph_clk_en(conf->bus, conf->rcc_mask);
    _enable(uart);
}

void uart_poweroff(uart_t uart)
{
    const uart_conf_t *conf = &uart_config[uart];
    pfic_disable_interrupt(conf->irqn);
    conf->dev->CTLR1 &= ~USART_CTLR1_UE;
    periph_clk_dis(conf->bus, conf->rcc_mask);
}
