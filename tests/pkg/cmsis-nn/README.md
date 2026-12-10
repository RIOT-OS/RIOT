## ARM CMSIS-NN package

This application shows how to use the neural network API provided by the ARM
CMSIS-NN package in order to determine the type of "object" present in an RGB
image. The network and its weights come from the
[CIFAR-10 example of CMSIS 5](https://github.com/ARM-software/CMSIS_5/tree/5.7.0/CMSIS/NN/Examples/ARM/arm_nn_examples/cifar10).
The network uses the s8 API of CMSIS-NN, its weights were
quantized for the q7 API of CMSIS 5 (see the comment at the top of `main.c`).
The images are part of the [CIFAR-10 dataset](http://www.cs.toronto.edu/~kriz/cifar.html)
which contains 10 classes of objects: plane, car, cat, bird, deer, dog, frog,
horse, ship and truck.

Expected output
---------------

```
Predicted class: cat (95 %)
```

Change the input image
----------------------

Use the `generate_image.py` script and the `-i` option to generate a new
input image.
For example, the following command
```
./generate_image.py -i 1
```
will generate an input containing an image with a boat.

The generated image is displayed at the end of the script execution, for visual
validation of the prediction made by the neural network running on the device.

Note that each time a new image is generated, the firmware must be rebuilt so
that it embeds the new image.
