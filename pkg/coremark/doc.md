@defgroup pkg_coremark CoreMark CPU benchmark
@ingroup  pkg
@brief    EEMBC CoreMark CPU benchmark

CoreMark is a small benchmark by EEMBC that measures the performance of the
CPU core. It runs list processing, matrix manipulation, a state machine and
CRC calculations, and validates its own results with CRC checksums. The
results are given in iterations per second; dividing them by the core clock
in MHz gives the commonly reported CoreMark/MHz figure.

## Usage

Add the package to your application and call `coremark_main()` from
`coremark_riot.h`:

```makefile
USEPKG += coremark
```

The calling thread needs a sufficiently large stack, see `tests/pkg/coremark`
for an example.

## Configuration

- `CONFIG_COREMARK_ITERATIONS`: number of iterations. With the default of `0`,
  the number is determined automatically so that the benchmark runs for at
  least 10 seconds.
- `COREMARK_CFLAGS_OPT`: additional compiler flags for the benchmark and its
  porting layer only, e.g. `COREMARK_CFLAGS_OPT="-O3"`. RIOT builds with `-Os`
  by default on most platforms, while most published results use `-O2` or
  `-O3`. The effective optimization level is part of the benchmark output.
  To use it with `BUILD_IN_DOCKER=1`, add `DOCKER_ENV_VARS += COREMARK_CFLAGS_OPT`
  to the application Makefile before including `Makefile.include`.

About 2 kB of RAM are needed for the benchmark data, which is statically
allocated.

The time is measured with `ZTIMER_USEC`.

## License

The CoreMark sources are licensed under the Apache License 2.0. The use of the
CoreMark name is subject to the CoreMark Acceptable Use Agreement. Results may
only be reported as CoreMark results if the run and reporting rules from the
upstream README are followed, in particular the benchmark sources must not be
modified.

@see https://github.com/eembc/coremark
