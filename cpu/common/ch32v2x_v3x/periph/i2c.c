/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32v2x_v3x
 * @ingroup         drivers_periph_i2c
 * @brief           Polling I2C master for CH32V20x and CH32V30x
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>

#include "irq.h"
#include "mutex.h"
#include "periph/i2c.h"

/* Bound each hardware wait independently, including clock stretching. */
#define POLL_LIMIT      (CLOCK_CORECLOCK / 1000U)

static mutex_t _locks[I2C_NUMOF];

static uint32_t _clock_mask(i2c_t dev)
{
    return (i2c_config[dev].dev == I2C1) ? RCC_I2C1EN : RCC_I2C2EN;
}

void i2c_init_pins(i2c_t dev)
{
    assert(dev < I2C_NUMOF);
    const i2c_conf_t *conf = &i2c_config[dev];
    assert((conf->dev == I2C1 && conf->remap <= 1) ||
           (conf->dev == I2C2 && !conf->remap));

    unsigned state = irq_disable();
    periph_clk_en(APB2, RCC_AFIOEN | RCC_IOPBEN);
    unsigned scl = 10;
    if (conf->dev == I2C1) {
        scl = conf->remap ? 8 : 6;
        AFIO->PCFR1 = (AFIO->PCFR1 & ~AFIO_PCFR1_I2C1_REMAP) |
                      (conf->remap ? AFIO_PCFR1_I2C1_REMAP : 0);
    }

    /* All mappings use adjacent SCL/SDA pins in the same configuration
     * register. Release both lines before selecting AF open-drain, 50 MHz. */
    GPIOB->BSHR = 3U << scl;
    volatile uint32_t *reg = (scl < 8) ? &GPIOB->CFGLR : &GPIOB->CFGHR;
    unsigned shift = (scl % 8) * 4;
    uint32_t mode = GPIO_CFGLR_CNF0 | GPIO_CFGLR_MODE0;
    *reg = (*reg & ~(0xffU << shift)) | ((mode | (mode << 4)) << shift);
    irq_restore(state);
}

static void _configure(i2c_t dev)
{
    I2C_TypeDef *i2c = i2c_config[dev].dev;
    uint32_t speed = i2c_config[dev].speed;
    uint32_t pclk = periph_apb_clk(APB1);
    uint32_t mhz = pclk / MHZ(1);
    /* Cap the six-bit timing fields at 60 MHz to leave room for TRISE + 1.
     * The SCL divider still uses the actual APB1 clock. */
    if (mhz > 60) {
        mhz = 60;
    }
    assert(speed == I2C_SPEED_LOW || speed == I2C_SPEED_NORMAL || speed == I2C_SPEED_FAST);
    bool fast = speed == I2C_SPEED_FAST;
    uint32_t divisor = (fast ? 3U : 2U) * speed;
    uint32_t ccr = (pclk + divisor - 1) / divisor;
    assert(ccr >= (fast ? 1U : 4U) && ccr <= I2C_CKCFGR_CCR);

    i2c->CTLR1 = I2C_CTLR1_SWRST;
    i2c->CTLR1 = 0;
    i2c->CTLR2 = mhz;
    i2c->CKCFGR = ccr | (fast ? I2C_CKCFGR_FS : 0);
    i2c->RTR = (fast ? (mhz * 3 / 10) : mhz) + 1;
    i2c->OADDR1 = I2C_AcknowledgedAddress_7bit;
}

void i2c_init(i2c_t dev)
{
    assert(dev < I2C_NUMOF);
    mutex_init(&_locks[dev]);
    i2c_init_pins(dev);
    /* Peripheral initialization runs before the first thread is active. */
    unsigned state = irq_disable();
    periph_clk_en(APB1, _clock_mask(dev));
    _configure(dev);
    periph_clk_dis(APB1, _clock_mask(dev));
    irq_restore(state);
}

void i2c_acquire(i2c_t dev)
{
    assert(dev < I2C_NUMOF);
    mutex_lock(&_locks[dev]);
    unsigned state = irq_disable();
    periph_clk_en(APB1, _clock_mask(dev));
    i2c_config[dev].dev->CTLR1 = I2C_CTLR1_PE;
    irq_restore(state);
}

static int _wait_stop(I2C_TypeDef *i2c)
{
    for (unsigned i = 0; i < POLL_LIMIT; ++i) {
        if (!(i2c->CTLR1 & I2C_CTLR1_STOP) && !(i2c->STAR2 & I2C_STAR2_MSL)) {
            return 0;
        }
    }
    return -ETIMEDOUT;
}

/* Abort a failed transfer or close an unfinished NOSTOP transaction.
 * Never generate STOP on a bus owned by another master. */
static int _abort_transfer(i2c_t dev, int error)
{
    I2C_TypeDef *i2c = i2c_config[dev].dev;
    i2c->STAR1 = 0;
    if (error != -EAGAIN && (i2c->STAR2 & I2C_STAR2_MSL)) {
        i2c->CTLR1 = I2C_CTLR1_PE | I2C_CTLR1_STOP;
        if (_wait_stop(i2c) < 0) {
            error = -ETIMEDOUT;
        }
    }
    if (error == -ETIMEDOUT || error == -EIO) {
        _configure(dev);
        i2c->CTLR1 = I2C_CTLR1_PE;
    }
    return error;
}

void i2c_release(i2c_t dev)
{
    assert(dev < I2C_NUMOF);
    I2C_TypeDef *i2c = i2c_config[dev].dev;
    if (i2c->STAR2 & I2C_STAR2_MSL) {
        _abort_transfer(dev, 0);
    }
    unsigned state = irq_disable();
    i2c->CTLR1 = 0;
    periph_clk_dis(APB1, _clock_mask(dev));
    irq_restore(state);
    mutex_unlock(&_locks[dev]);
}

static int _wait(I2C_TypeDef *i2c, uint16_t flag)
{
    for (unsigned i = 0; i < POLL_LIMIT; ++i) {
        uint16_t status = i2c->STAR1;
        if (status & I2C_STAR1_ARLO) {
            return -EAGAIN;
        }
        if (status & I2C_STAR1_AF) {
            return (flag == I2C_STAR1_ADDR || flag == I2C_STAR1_ADD10) ? -ENXIO : -EIO;
        }
        if (status & (I2C_STAR1_BERR | I2C_STAR1_OVR)) {
            return -EIO;
        }
        if (status & I2C_STAR1_TIMEOUT) {
            return -ETIMEDOUT;
        }
        if (status & flag) {
            return 0;
        }
    }
    return -ETIMEDOUT;
}

static int _start(I2C_TypeDef *i2c)
{
    for (unsigned i = 0; i < POLL_LIMIT; ++i) {
        uint16_t status = i2c->STAR2;
        if (!(status & I2C_STAR2_BUSY) || (status & I2C_STAR2_MSL)) {
            /* Also clear ACK/POS left by the previous receive operation. */
            i2c->CTLR1 = I2C_CTLR1_PE | I2C_CTLR1_START;
            return _wait(i2c, I2C_STAR1_SB);
        }
    }
    return -ETIMEDOUT;
}

/* Leave ADDR set so the caller can arrange ACK/POS before releasing SCL. */
static int _address(I2C_TypeDef *i2c, uint16_t addr, uint8_t flags, bool read)
{
    if (flags & I2C_NOSTART) {
        uint16_t tx = I2C_STAR2_MSL | I2C_STAR2_TRA;
        return ((i2c->STAR2 & tx) == tx) ? 0 : -EINVAL;
    }

    int ret = _start(i2c);
    if (ret) {
        return ret;
    }
    uint8_t header = addr << 1;
    if (flags & I2C_ADDR10) {
        header = I2C_10BIT_MAGIC | ((addr >> 7) & 0x06);
        i2c->DATAR = header;
        ret = _wait(i2c, I2C_STAR1_ADD10);
        if (ret) {
            return ret;
        }
        i2c->DATAR = addr & 0xff;
        ret = _wait(i2c, I2C_STAR1_ADDR);
        if (ret || !read) {
            return ret;
        }
        /* Ten-bit reads repeat the high address byte with the read bit. */
        (void)i2c->STAR2;
        ret = _start(i2c);
        if (ret) {
            return ret;
        }
    }
    i2c->DATAR = header | (read ? I2C_READ : 0);
    return _wait(i2c, I2C_STAR1_ADDR);
}

int i2c_write_bytes(i2c_t dev, uint16_t addr, const void *data, size_t len,
                    uint8_t flags)
{
    if (dev >= I2C_NUMOF || (!data && len) ||
        (!(flags & I2C_NOSTART) && addr > ((flags & I2C_ADDR10) ? 0x3ff : 0x7f))) {
        return -EINVAL;
    }
    I2C_TypeDef *i2c = i2c_config[dev].dev;
    const uint8_t *buf = data;
    int ret = _address(i2c, addr, flags, false);
    if (ret) {
        return _abort_transfer(dev, ret);
    }
    (void)i2c->STAR2;
    for (size_t i = 0; i < len; ++i) {
        ret = _wait(i2c, I2C_STAR1_TXE);
        if (ret) {
            return _abort_transfer(dev, ret);
        }
        i2c->DATAR = buf[i];
    }
    if (len) {
        ret = _wait(i2c, I2C_STAR1_BTF);
        if (ret) {
            return _abort_transfer(dev, ret);
        }
    }
    if (!(flags & I2C_NOSTOP)) {
        i2c->CTLR1 |= I2C_CTLR1_STOP;
        ret = _wait_stop(i2c);
    }
    return ret ? _abort_transfer(dev, ret) : 0;
}

int i2c_read_bytes(i2c_t dev, uint16_t addr, void *data, size_t len, uint8_t flags)
{
    if (dev >= I2C_NUMOF || !data || !len || addr > ((flags & I2C_ADDR10) ? 0x3ff : 0x7f)) {
        return -EINVAL;
    }
    if (flags & (I2C_NOSTART | I2C_NOSTOP)) {
        return -EOPNOTSUPP;
    }
    I2C_TypeDef *i2c = i2c_config[dev].dev;
    uint8_t *buf = data;
    int ret = _address(i2c, addr, flags, true);
    if (ret) {
        return _abort_transfer(dev, ret);
    }

    /* Reading STAR2 after STAR1 clears ADDR and starts reception. The
     * one- and two-byte cases must arrange the final NACK immediately. */
    unsigned state = irq_disable();
    if (len == 1) {
        (void)i2c->STAR2;
        i2c->CTLR1 |= I2C_CTLR1_STOP;
        irq_restore(state);
        ret = _wait(i2c, I2C_STAR1_RXNE);
        if (ret) {
            return _abort_transfer(dev, ret);
        }
        *buf = i2c->DATAR;
    }
    else {
        i2c->CTLR1 |= I2C_CTLR1_ACK | ((len == 2) ? I2C_CTLR1_POS : 0);
        (void)i2c->STAR2;
        if (len == 2) {
            i2c->CTLR1 &= ~I2C_CTLR1_ACK;
        }
        irq_restore(state);

        while (len > 3) {
            ret = _wait(i2c, I2C_STAR1_RXNE);
            if (ret) {
                return _abort_transfer(dev, ret);
            }
            *buf++ = i2c->DATAR;
            --len;
        }
        if (len == 3) {
            /* BTF holds SCL low with two buffered bytes. NACK the last
             * byte before reading the first of the three. */
            ret = _wait(i2c, I2C_STAR1_BTF);
            if (ret) {
                return _abort_transfer(dev, ret);
            }
            i2c->CTLR1 &= ~I2C_CTLR1_ACK;
            *buf++ = i2c->DATAR;
        }
        ret = _wait(i2c, I2C_STAR1_BTF);
        if (ret) {
            return _abort_transfer(dev, ret);
        }
        state = irq_disable();
        i2c->CTLR1 |= I2C_CTLR1_STOP;
        *buf++ = i2c->DATAR;
        *buf = i2c->DATAR;
        irq_restore(state);
    }
    ret = _wait_stop(i2c);
    return ret ? _abort_transfer(dev, ret) : 0;
}
