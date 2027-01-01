/*
 * Copyright (C) 2019 Otto-von-Guericke-Universität Magdeburg
 *
 * This file is subject to the terms and conditions of the GNU Lesser General
 * Public License v2.1. See the file LICENSE in the top level directory for more
 * details.
 */

/**
 * @ingroup     sys_arduino_api
 * @{
 *
 * @file
 * @brief       Implementation of the Arduino 'SPI' interface
 *
 * @author      Marian Buschsieweke <marian.buschsieweke@ovgu.de>
 *
 * @}
 */

#ifdef MODULE_PERIPH_SPI

extern "C" {
#  include "assert.h"
}

#  include "mutex.h"

#  include "SPI.h"

#  if MODULE_PERIPH_SPI_RECONFIGURE
/* protects the variables below */
static mutex_t _pins_lock = MUTEX_INIT;
/* number of SPI.begin() calls without SPI.end() for each SPI bus */
static uint8_t _pins_reserved[SPI_NUMOF];
/* SPI buses whose pins are used otherwise by the sketch */
static uint8_t _pins_released;

/* the bitfield above has 8 bits, so only 8 SPI buses can be managed */
static_assert(SPI_NUMOF <= 8, "Devices with SPI_NUMOF > 8 are not supported!");

static void _reserve_pins(spi_t bus)
{
    uint8_t mask = 1U << (unsigned)bus;

    mutex_lock(&_pins_lock);
    _pins_reserved[bus]++;
    if (_pins_released & mask) {
        spi_init_pins(bus);
        _pins_released &= ~mask;
    }
    mutex_unlock(&_pins_lock);
}

static void _unreserve_pins(spi_t bus)
{
    mutex_lock(&_pins_lock);
    if (_pins_reserved[bus]) {
        _pins_reserved[bus]--;
    }
    mutex_unlock(&_pins_lock);
}

static inline bool _is_reserved(spi_t bus)
{
    return _pins_reserved[bus] > 0;
}

/* used in base.cpp, returns the bitmask of the buses that use the pin */
uint8_t arduino_spi_get_buses(gpio_t pin)
{
    uint8_t buses = 0;

    if (!gpio_is_valid(pin)) {
        return 0;
    }

    for (uint8_t i = 0; i < SPI_NUMOF; i++) {
        spi_t bus = SPI_DEV(i);

        if ((pin == spi_pin_clk(bus)) || (pin == spi_pin_mosi(bus)) ||
            (pin == spi_pin_miso(bus))) {
            buses |= 1U << i;
        }
    }
    return buses;
}

/* used in base.cpp, returns true if the pin is reserved by SPI.begin() */
bool arduino_spi_is_reserved(gpio_t pin)
{
    uint8_t buses = arduino_spi_get_buses(pin);

    for (uint8_t i = 0; i < SPI_NUMOF; i++) {
        if ((buses & (1U << i)) && _is_reserved(SPI_DEV(i))) {
            return true;
        }
    }
    return false;
}

/* used in base.cpp, does nothing if the bus is reserved by SPI.begin(),
 * returns the bitmask of the buses that were released */
uint8_t arduino_spi_release_buses(gpio_t pin)
{
    uint8_t buses = arduino_spi_get_buses(pin);

    if (!buses) {
        return 0;
    }

    mutex_lock(&_pins_lock);
    buses &= ~_pins_released;
    for (uint8_t i = 0; i < SPI_NUMOF; i++) {
        if (_pins_reserved[i]) {
            buses &= ~(1U << i);
        }
        if (buses & (1U << i)) {
            spi_deinit_pins(SPI_DEV(i));
        }
    }
    _pins_released |= buses;
    mutex_unlock(&_pins_lock);

    return buses;
}
#  else
static inline void _reserve_pins(spi_t bus)
{
    (void)bus;
}

static inline void _unreserve_pins(spi_t bus)
{
    (void)bus;
}

static inline bool _is_reserved(spi_t bus)
{
    (void)bus;
    return true;
}
#  endif

SPISettings::SPISettings(uint32_t clock_hz, uint8_t bitOrder, uint8_t dataMode)
{
    (void)bitOrder;

    static const spi_clk_t clocks[] = {
        SPI_CLK_10MHZ, SPI_CLK_5MHZ, SPI_CLK_1MHZ, SPI_CLK_400KHZ
    };
    static const uint32_t steps [] = {
        10000000, 5000000, 1000000, 400000
    };

    assert(bitOrder == MSBFIRST);
    switch(dataMode) {
    default:
    case SPI_MODE0:
        mode = SPI_MODE_0;
        break;
    case SPI_MODE1:
        mode = SPI_MODE_1;
        break;
    case SPI_MODE2:
        mode = SPI_MODE_2;
        break;
    case SPI_MODE3:
        mode = SPI_MODE_3;
        break;
    }

    for (uint8_t i = 0; i < ARRAY_SIZE(steps); i++) {
        if (clock_hz >= steps[i]) {
            clock = clocks[i];
            return;
        }
    }

    clock = SPI_CLK_100KHZ;
}

SPIClass::SPIClass(spi_t spi_dev)
{
    /* Check if default SPI interface is valid. Casting to int to avoid
     * bogus type-limits warning here. */
    static_assert((int)ARDUINO_SPI_INTERFACE <= (int)SPI_NUMOF,
                  "spi_dev out of bounds");
    this->spi_dev = spi_dev;
    this->settings = SPISettings();
    this->is_transaction = false;
    rmutex_init(&this->mut);
}

void SPIClass::begin()
{
    _reserve_pins(spi_dev);
}

void SPIClass::end()
{
    _unreserve_pins(spi_dev);
}

void SPIClass::beginTransaction(SPISettings settings)
{
    /* SPI.begin() has to be called before */
    assert(_is_reserved(spi_dev));
    rmutex_lock(&mut);
    /* Call spi_acquire first to prevent data races */
    spi_acquire(spi_dev, SPI_CS_UNDEF, settings.mode, settings.clock);
    is_transaction = true;
}

void SPIClass::endTransaction()
{
    is_transaction = false;
    spi_release(spi_dev);
    rmutex_unlock(&mut);
}

void SPIClass::transfer(void *buf, size_t count)
{
    /* SPI.begin() has to be called before */
    assert(_is_reserved(spi_dev));
    rmutex_lock(&mut);

    if (!is_transaction) {
        spi_acquire(spi_dev, SPI_CS_UNDEF, settings.mode, settings.clock);
    }
    spi_transfer_bytes(spi_dev, SPI_CS_UNDEF, false, buf, buf, count);
    if (!is_transaction) {
        spi_release(spi_dev);
    }

    rmutex_unlock(&mut);
}

void SPIClass::setBitOrder(uint8_t order)
{
    (void)order;
    assert(order == MSBFIRST);
}

void SPIClass::setDataMode(uint8_t dataMode)
{
    switch(dataMode) {
    default:
    case SPI_MODE0:
        settings.mode = SPI_MODE_0;
        break;
    case SPI_MODE1:
        settings.mode = SPI_MODE_1;
        break;
    case SPI_MODE2:
        settings.mode = SPI_MODE_2;
        break;
    case SPI_MODE3:
        settings.mode = SPI_MODE_3;
        break;
    }
}

void SPIClass::setClockDivider(uint8_t divider)
{
    static const spi_clk_t clocks[] = {
        SPI_CLK_5MHZ, SPI_CLK_1MHZ, SPI_CLK_400KHZ, SPI_CLK_100KHZ
    };

    assert(divider < ARRAY_SIZE(clocks));
    settings.clock = clocks[divider];
}

SPIClass SPI(SPI_DEV(ARDUINO_SPI_INTERFACE));

#else /* MODULE_PERIPH_SPI */
typedef int dont_be_pedantic;
#endif /* MODULE_PERIPH_SPI */
