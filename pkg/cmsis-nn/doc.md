@defgroup pkg_cmsis-nn CMSIS-NN
@ingroup  pkg
@brief    Optimized neural network kernels for Arm Cortex-M CPUs

CMSIS-NN is a library of neural network kernels optimized for the Arm
Cortex-M CPUs. It uses the DSP and MVE (Helium) extensions when the CPU
provides them, and falls back to portable C code otherwise.

Since CMSIS 6, CMSIS-NN is maintained in its own repository and is no longer
part of CMSIS. Its API follows the TensorFlow Lite quantization scheme: int8
and int16 (s8/s16) tensors, with a zero point (offset) and a
multiplier/shift pair to requantize the results. The q7/q15 functions of the
version shipped with CMSIS 5 were removed.

## Usage

Add the package to the application Makefile:

```
USEPKG += cmsis-nn
```

The API is declared in `arm_nnfunctions.h`. See `tests/pkg/cmsis-nn` for an
example of a small convolutional network.

## License

Licensed under Apache 2.0.

@see https://github.com/ARM-software/CMSIS-NN
