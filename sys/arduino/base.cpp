/*
 * Copyright (C) 2015 Freie Universität Berlin
 *
 * This file is subject to the terms and conditions of the GNU Lesser General
 * Public License v2.1. See the file LICENSE in the top level directory for more
 * details.
 */

/**
 * @ingroup     sys_arduino
 * @{
 *
 * @file
 * @brief       Implementation of Arduino core functionality
 *
 * @author      Hauke Petersen <hauke.petersen@fu-berlin.de>
 *
 * @}
 */

#include "arduino_board.h"
#include "assert.h"
#include "periph/adc.h"
#include "periph/gpio.h"
#include "periph/pwm.h"
#include "ztimer.h"

#include "arduino.hpp"

/* defined in SPI.cpp */
uint8_t arduino_spi_get_buses(gpio_t pin);
uint8_t arduino_spi_release_bus(gpio_t pin);

#if MODULE_PERIPH_PWM
/*
 * Bitfield for the state of the PWM devices.
 * 0: Not initialized
 * 1: Successfully initialized
 */
static uint8_t pwm_dev_state;
/* PWM devices to be initialized again since SPI used some of their pins */
static uint8_t pwm_dev_reinit;
#endif

#if IS_USED(MODULE_PERIPH_ADC) && defined(ARDUINO_ANALOG_PIN_LAST)
/*
 * Bitfield for the state of the ADC-channels.
 * 0: Not initialized
 * 1: Successfully initialized
 */
static uint16_t adc_line_state;
#endif

/* release the SPI bus that uses the pin as SCK, MISO or MOSI signal */
static void arduino_spi_release_pin(gpio_t pin)
{
#if IS_USED(MODULE_PERIPH_SPI) && IS_USED(MODULE_PERIPH_SPI_RECONFIGURE)
    uint8_t released = arduino_spi_release_bus(pin);

    if (!released) {
        return;
    }

    /* PWM and ADC pins that were used for SPI have to be initialized again */
#if MODULE_PERIPH_PWM
    for (unsigned i = 0; i < ARRAY_SIZE(arduino_pwm_list); i++) {
        if (arduino_spi_get_buses(arduino_pinmap[arduino_pwm_list[i].pin]) & released) {
            pwm_dev_reinit |= (1 << arduino_pwm_list[i].dev);
        }
    }
#endif
#if IS_USED(MODULE_PERIPH_ADC) && defined(ARDUINO_ANALOG_PIN_LAST)
    adc_line_state = 0;
#endif
#else
    (void)pin;
#endif
}

void pinMode(int pin, int mode)
{
    if ((pin > ARDUINO_PIN_LAST) || (pin < 0) ||
            !gpio_is_valid(arduino_pinmap[pin])) {
        assert(0);
        return;
    }
    gpio_mode_t m = GPIO_OUT;

    if (mode == INPUT) {
        m = GPIO_IN;
    }
    else if (mode == INPUT_PULLUP) {
        m = GPIO_IN_PU;
    }

    arduino_spi_release_pin(arduino_pinmap[pin]);
    gpio_init(arduino_pinmap[pin], m);
}

#if MODULE_PERIPH_PWM
static int _get_pwm_pin_idx(int pin)
{
    for (uint8_t i = 0; i < ARRAY_SIZE(arduino_pwm_list); ++i) {
        if (arduino_pwm_list[i].pin == pin) {
            return i;
        }
    }

    return -1;
}
#endif

void digitalWrite(int pin, int state)
{
    assert(gpio_is_valid(arduino_pinmap[pin]));
    gpio_write(arduino_pinmap[pin], state);

#if MODULE_PERIPH_PWM
    /* the pin is still controlled by the PWM device if it is initialized */
    int pin_idx = pwm_dev_state ? _get_pwm_pin_idx(pin) : -1;
    if ((pin_idx != -1) &&
        (pwm_dev_state & (1 << arduino_pwm_list[pin_idx].dev))) {
        pwm_set(arduino_pwm_list[pin_idx].dev, arduino_pwm_list[pin_idx].chan,
                state ? ARDUINO_PWM_STEPS : 0);
    }
#endif
}

int digitalRead(int pin)
{
    assert(gpio_is_valid(arduino_pinmap[pin]));
    if (gpio_read(arduino_pinmap[pin])) {
        return HIGH;
    }
    else {
        return LOW;
    }
}

void delay(unsigned long msec)
{
    ztimer_sleep(ZTIMER_MSEC, msec);
}

void delayMicroseconds(unsigned long usec)
{
    ztimer_sleep(ZTIMER_USEC, usec);
}

unsigned long micros()
{
    return ztimer_now(ZTIMER_USEC);
}

unsigned long millis()
{
    return ztimer_now(ZTIMER_MSEC);
}

#if IS_USED(MODULE_PERIPH_ADC) && defined(ARDUINO_ANALOG_PIN_LAST)
static gpio_t _get_analog_pin(int arduino_pin)
{
    switch (arduino_pin) {
#ifdef ARDUINO_PIN_A0
        case 0: return ARDUINO_PIN_A0;
#endif
#ifdef ARDUINO_PIN_A1
        case 1: return ARDUINO_PIN_A1;
#endif
#ifdef ARDUINO_PIN_A2
        case 2: return ARDUINO_PIN_A2;
#endif
#ifdef ARDUINO_PIN_A3
        case 3: return ARDUINO_PIN_A3;
#endif
#ifdef ARDUINO_PIN_A4
        case 4: return ARDUINO_PIN_A4;
#endif
#ifdef ARDUINO_PIN_A5
        case 5: return ARDUINO_PIN_A5;
#endif
#ifdef ARDUINO_PIN_A6
        case 6: return ARDUINO_PIN_A6;
#endif
#ifdef ARDUINO_PIN_A7
        case 7: return ARDUINO_PIN_A7;
#endif
#ifdef ARDUINO_PIN_A8
        case 8: return ARDUINO_PIN_A8;
#endif
#ifdef ARDUINO_PIN_A9
        case 9: return ARDUINO_PIN_A9;
#endif
#ifdef ARDUINO_PIN_A10
        case 10: return ARDUINO_PIN_A10;
#endif
#ifdef ARDUINO_PIN_A11
        case 11: return ARDUINO_PIN_A11;
#endif
#ifdef ARDUINO_PIN_A12
        case 12: return ARDUINO_PIN_A12;
#endif
#ifdef ARDUINO_PIN_A13
        case 13: return ARDUINO_PIN_A13;
#endif
#ifdef ARDUINO_PIN_A14
        case 14: return ARDUINO_PIN_A14;
#endif
#ifdef ARDUINO_PIN_A15
        case 15: return ARDUINO_PIN_A15;
#endif
        default: return GPIO_UNDEF;
    }
}

int analogRead(int arduino_pin)
{
#if ARDUINO_ANALOG_PIN_LAST > 15
#  error "Implementation currently not compatible with more than 16 analog pins"
#endif
    int adc_value;

    /* Check if the ADC line is valid */
    assert((arduino_pin >= 0) && (arduino_pin <= (int)ARDUINO_ANALOG_PIN_LAST));

    arduino_spi_release_pin(_get_analog_pin(arduino_pin));

    /* Initialization of given ADC channel */
    if (!(adc_line_state & (1UL << arduino_pin))) {
        if (adc_init(arduino_analog_map[arduino_pin]) != 0) {
            return -1;
        }
        /* The ADC channel is initialized */
        adc_line_state |= (1 << arduino_pin);
    }

    /* Read the ADC channel */
    adc_value = adc_sample(arduino_analog_map[arduino_pin], ADC_RES_10BIT);

    return adc_value;
}
#endif

#if MODULE_PERIPH_PWM
void analogWrite(int pin, int value)
{
    /* Clamp given value within bounds */
    if (value < 0) {
        value = 0;
    }
    if ((unsigned)value >= ARDUINO_PWM_STEPS) {
        value = ARDUINO_PWM_STEPS - 1;
    }

    /* Check if the PWM pin is valid */
    int pin_idx = _get_pwm_pin_idx(pin);
    if (pin_idx == -1) {
        /* Set to digital write if not a PWM pin */
        pinMode(pin, OUTPUT);
        return;
    }

    arduino_spi_release_pin(arduino_pinmap[pin]);

    /* Initialization of given PWM pin */
    if (!(pwm_dev_state & ~pwm_dev_reinit & (1 << arduino_pwm_list[pin_idx].dev))) {
        /* pwm_init initializes the pins of all channels of the PWM device */
        for (unsigned i = 0; i < ARRAY_SIZE(arduino_pwm_list); i++) {
            if (arduino_pwm_list[i].dev == arduino_pwm_list[pin_idx].dev) {
                arduino_spi_release_pin(arduino_pinmap[arduino_pwm_list[i].pin]);
            }
        }
        if (pwm_init(arduino_pwm_list[pin_idx].dev,
                     ARDUINO_PWM_MODE, ARDUINO_PWM_FREQU, ARDUINO_PWM_STEPS) == 0) {
            return;
        }
        /* The PWM channel is initialized */
        pwm_dev_state |= (1 << arduino_pwm_list[pin_idx].dev);
        pwm_dev_reinit &= ~(1 << arduino_pwm_list[pin_idx].dev);
    }

    /* Write analog value */
    pwm_set(arduino_pwm_list[pin_idx].dev, arduino_pwm_list[pin_idx].chan, value);
}
#endif /* MODULE_PERIPH_PWM */
