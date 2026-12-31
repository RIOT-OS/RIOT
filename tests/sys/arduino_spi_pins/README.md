# Test of the Arduino SPI pins used for different purposes

The test checks that a sketch can use the pins of the Arduino SPI bus
alternately as SPI, digital, PWM and analog pins.

## Hardware

Connect the MOSI and MISO pins with a jumper wire. No other hardware must be
connected to the pins of the SPI bus.

| Board          | MOSI     | MISO     | CS  |
|----------------|----------|----------|-----|
| default        | D11      | D12      | D10 |
| `arduino-mkr*` | D8       | D10      | D7  |
| `feather-m0*`  | D23 (MO) | D22 (MI) | D10 |

Other pins can be specified by the variables `PIN_MOSI`, `PIN_MISO` and
`PIN_CS`.

## Running the test

With the pins connected, the test can be executed automatically with:

```
BOARD=... make -C tests/sys/arduino_spi_pins flash test-with-config
```

## Expected result

The pins to be connected are printed until the test is started by entering `s`
in the terminal. For example, the output for `stm32f769i-disco` is:

```
Connect MOSI = D11 = GPIO_PIN(1,15) with MISO = D12 = GPIO_PIN(1,14), then press s to start the test
Test 1: digitalWrite() before SPI.begin(): OK
Test 2: SPI.transfer() after SPI.begin(): OK
Test 3: SPI.transfer() after pinMode(): OK
Test 4: digitalWrite() after SPI.end(): OK
Test 5: SPI.transfer() after SPI.begin() again: OK
Test 6: analogWrite() after SPI.end(): 25% OK, 75% OK
Test 7: digitalWrite() after analogWrite(): OK
Test 8: analogWrite() after digitalWrite(): OK
Test 9: SPI.transfer() after analogWrite(): OK
Test 10: analogWrite() after SPI.transfer(): OK
Test 11: analogRead() after SPI.transfer(): SKIPPED
TEST PASSED
```

Tests that aren't supported by the board are skipped:

- Tests 6 to 10 require that D11 is the MOSI pin and a PWM pin.
- Tests 11 to 13 require that the MISO pin is also an analog pin.

The PWM tests (6 to 10) and the analog tests (11 to 13) can also be disabled using:
```
TEST_PWM=0 TEST_ANALOG=0 BOARD=... make -C tests/sys/arduino_spi_pins flash test-with-config
```
