# Test of the Arduino SPI pins used as GPIO, PWM and SPI pins

The test checks that a sketch can use the pins of the Arduino SPI bus as GPIO
and PWM pins as long as SPI isn't used, and that `SPI.begin()` configures them
as SPI pins again.

## Hardware

Connect the MOSI and MISO pins with a jumper wire. No other hardware must be
connected to the pins of the SPI bus.

| Board           | MOSI     | MISO     | CS  |
|-----------------|----------|----------|-----|
| default         | D11      | D12      | D10 |
| `arduino-mkr*`  | D8       | D10      | D7  |
| `feather-m0*`   | D23 (MO) | D22 (MI) | D10 |

Other pins can be specified by the variables `PIN_MOSI`, `PIN_MISO` and
`PIN_CS`.

If D11 to D13 aren't the pins of SPI_DEV(0), as on the Adafruit Metro
ESP32-S2/S3, the SPI interface has to be specified:

```
CFLAGS=-DARDUINO_SPI_INTERFACE=1 BOARD=adafruit-metro-esp32s2 make -C tests/sys/arduino_spi_pins flash term
```

## Expected result

The pins to be connected are printed at startup, for example for
`esp32h2-devkit`. The test starts after entering `s` in the terminal.

```
Connect MOSI = D11 = GPIO0 with MISO = D12 = GPIO5, then press s to start the test
Test 1: digitalWrite() before SPI.begin(): OK
Test 2: SPI.transfer() after SPI.begin(): OK
Test 3: SPI.transfer() with CS pin as output: OK
Test 4: digitalWrite() after SPI.end(): OK
Test 5: SPI.transfer() without SPI.begin(): OK
Test 6: analogWrite() after SPI.end(): 25% OK, 75% OK
Test 7: digitalWrite() after analogWrite(): OK
Test 8: analogWrite() after digitalWrite(): OK
Test 9: SPI.transfer() after analogWrite(): OK
Test 10: analogWrite() after SPI.transfer(): OK
Test 11: analogRead() after SPI.transfer(): SKIPPED
TEST PASSED
```

Tests 6 to 10 are skipped if MOSI isn't D11 or if D11 isn't a PWM pin. Tests 11
to 13 are only executed on `esp32c3-devkit` and `esp32c6-devkit`, where MISO is
also the analog pin A2.
