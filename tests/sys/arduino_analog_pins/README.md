# Arduino analog pins

This application initializes and reads all Arduino analog pins `A0`, `A1`, ... of
a board with `analogRead()` and prints the ADC line and the value of each pin.

It checks that the ADC line of each analog pin can be initialized and read,
which means that the mapping of Arduino analog pins to ADC lines works. An ADC
line that doesn't exist fails the assertion in `adc_init` or let `analogRead`
return -1. To check if an analog pin reads the right pin of the board, connect
it to GND or the supply voltage and compare the value.

```
BOARD=<board> make -C tests/sys/arduino_analog_pins flash test
```
