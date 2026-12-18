@defgroup pkg_tflite-micro   Tensorflow Lite Micro
@ingroup  pkg
@brief    Portable C++ library for signal processing and machine learning inferencing

## Usage

The package can be used with `USEPKG += tflite-micro`. It requires C++17,
which the package enables.

The models are run with the `tflite::MicroInterpreter` class declared in
`tensorflow/lite/micro/micro_interpreter.h`, see the `tests/pkg/tflite-micro`
application for an example.

## Optimized kernels

On Cortex-M CPUs, the reference kernels are replaced by the ones optimized
with @ref pkg_cmsis-nn, when they exist: most int8 and int16
kernels (convolution, fully connected, pooling, softmax...) are optimized.
This is done with the `tflite-micro-kernels-cmsis_nn` module, used by
default. It can be disabled to use the reference kernels with:

```
DISABLE_MODULE += tflite-micro-kernels-cmsis_nn
```

## License

Licensed under Apache 2.0.

@see https://github.com/tensorflow/tflite-micro
