/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32v2x_v3x
 * @ingroup         drivers_periph_spi
 * @brief           Polling SPI master for CH32V20x and CH32V30x
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <assert.h>

#include "container.h"
#include "irq.h"
#include "mutex.h"
#include "periph/spi.h"

static mutex_t _locks[SPI_NUMOF];

static const uint32_t _rates[] = {
    [SPI_CLK_100KHZ] = KHZ(100),
    [SPI_CLK_400KHZ] = KHZ(400),
    [SPI_CLK_1MHZ]   = MHZ(1),
    [SPI_CLK_5MHZ]   = MHZ(5),
    [SPI_CLK_10MHZ]  = MHZ(10),
};

static uint16_t _prescaler(bus_t bus, spi_clk_t clk)
{
    assert((unsigned)clk < ARRAY_SIZE(_rates));
    uint32_t pclk = periph_apb_clk(bus);
    /* BR encodes divisors 2, 4, ..., 256. Round down the bus speed,
     * saturating at the slowest hardware setting. */
    unsigned br = 0;
    while (br < 7 && pclk > (_rates[clk] << (br + 1))) {
        ++br;
    }
    return br * SPI_CTLR1_BR_0;
}

void spi_init_pins(spi_t bus)
{
    assert(bus < SPI_NUMOF);
    const spi_conf_t *conf = &spi_config[bus];
    GPIO_TypeDef *port;
    unsigned sck;
    uint32_t remap;

    assert(conf->remap <= 1);
    switch ((uintptr_t)conf->dev) {
        case SPI1_BASE:
            port = conf->remap ? GPIOB : GPIOA;
            sck = conf->remap ? 3 : 5;
            remap = AFIO_PCFR1_SPI1_REMAP;
            break;
        case SPI2_BASE:
            assert(!conf->remap);
            port = GPIOB;
            sck = 13;
            remap = 0;
            break;
#ifdef SPI3_BASE
        case SPI3_BASE:
            port = conf->remap ? GPIOC : GPIOB;
            sck = conf->remap ? 10 : 3;
            remap = AFIO_PCFR1_SPI3_REMAP;
            break;
#endif
        default:
            assert(0);
            return;
    }

    unsigned index = ((uintptr_t)port - GPIOA_BASE) / (GPIOB_BASE - GPIOA_BASE);
    unsigned state = irq_disable();
    periph_clk_en(APB2, RCC_AFIOEN | (RCC_IOPAEN << index));
    if (remap) {
        AFIO->PCFR1 = (AFIO->PCFR1 & ~remap) | (conf->remap ? remap : 0);
    }

    /* Each mapping has consecutive SCK, MISO, MOSI pins in one register.
     * SCK and MOSI are 50 MHz AF push-pull; MISO is a floating input. */
    volatile uint32_t *reg = (sck < 8) ? &port->CFGLR : &port->CFGHR;
    unsigned shift = (sck % 8) * 4;
    uint32_t output = GPIO_CFGLR_CNF0_1 | GPIO_CFGLR_MODE0;
    uint32_t pins = output | (GPIO_CFGLR_CNF0_0 << 4) | (output << 8);
    *reg = (*reg & ~(0xfffU << shift)) | (pins << shift);
    irq_restore(state);
}

void spi_init(spi_t bus)
{
    assert(bus < SPI_NUMOF);
    const spi_conf_t *conf = &spi_config[bus];
    mutex_init(&_locks[bus]);

    unsigned state = irq_disable();
    volatile uint32_t *reset = (conf->bus == APB1) ? &RCC->APB1PRSTR : &RCC->APB2PRSTR;
    periph_clk_en(conf->bus, conf->rcc_mask);
    *reset |= conf->rcc_mask;
    *reset &= ~conf->rcc_mask;
    periph_clk_dis(conf->bus, conf->rcc_mask);
    irq_restore(state);
    spi_init_pins(bus);
}

int spi_init_cs(spi_t bus, spi_cs_t cs)
{
    if (bus >= SPI_NUMOF) {
        return SPI_NODEV;
    }
    /* Preload OUTDR high before switching to output to avoid a CS pulse. */
    if (gpio_init(cs, GPIO_IN_PU) < 0 || gpio_init(cs, GPIO_OUT) < 0) {
        return SPI_NOCS;
    }
    return SPI_OK;
}

void spi_acquire(spi_t bus, spi_cs_t cs, spi_mode_t mode, spi_clk_t clk)
{
    assert(bus < SPI_NUMOF);
    assert((unsigned)mode <= SPI_MODE_3);
    (void)cs;
    const spi_conf_t *conf = &spi_config[bus];
    mutex_lock(&_locks[bus]);
    unsigned state = irq_disable();
    periph_clk_en(conf->bus, conf->rcc_mask);
    irq_restore(state);

    /* RIOT mode bits match CPOL:CPHA. Use software NSS, 8 bits, MSB first. */
    conf->dev->CTLR1 = SPI_CTLR1_MSTR | SPI_CTLR1_SSM | SPI_CTLR1_SSI |
                       _prescaler(conf->bus, clk) | mode;
    conf->dev->CTLR1 |= SPI_CTLR1_SPE;
}

void spi_release(spi_t bus)
{
    assert(bus < SPI_NUMOF);
    const spi_conf_t *conf = &spi_config[bus];
    conf->dev->CTLR1 &= ~SPI_CTLR1_SPE;
    unsigned state = irq_disable();
    periph_clk_dis(conf->bus, conf->rcc_mask);
    irq_restore(state);
    mutex_unlock(&_locks[bus]);
}

void spi_transfer_bytes(spi_t bus, spi_cs_t cs, bool cont,
                        const void *out, void *in, size_t len)
{
    assert(bus < SPI_NUMOF);
    SPI_TypeDef *spi = spi_config[bus].dev;
    const uint8_t *tx = out;
    uint8_t *rx = in;

    if (cs != SPI_CS_UNDEF) {
        gpio_clear(cs);
    }
    for (size_t i = 0; i < len; ++i) {
        while (!(spi->STATR & SPI_STATR_TXE)) {}
        spi->DATAR = tx ? tx[i] : 0;
        while (!(spi->STATR & SPI_STATR_RXNE)) {}
        /* Drain every received byte, including during write-only transfers. */
        uint8_t byte = spi->DATAR;
        if (rx) {
            rx[i] = byte;
        }
    }
    /* RXNE can precede the last clock edge. */
    while (spi->STATR & SPI_STATR_BSY) {}
    if (!cont && cs != SPI_CS_UNDEF) {
        gpio_set(cs);
    }
}
