---
title: Build System Basics
description: This page describes the basic concepts of the RIOT build system.
---

## FEATURES

### What is a FEATURE?

A `FEATURE` is a mean of specifying valid/invalid dependencies and configurations.

Whenever a `FEATURE` is used there should be at some level a hardware requirement,
whether this is a _radio_, a _bus_ of a specific core architecture.

This is not a hard line, in some cases the line can be harder to establish than
others. There are complicated cases like `netif` since a network interface could
be fully implemented in software as a loop-back.

It's also important to note that a `FEATURE` does not mean there is a `MODULE`
with the same name. There could be many implementations for the same `FEATURE`.
The fact that many `FEATURES` translate directly into a `MODULE` is only by
convenience.

e.g.
```makefile
# all periph features correspond to a periph submodule
USEMODULE += $(filter periph_%,$(FEATURES_USED))
```

### Providing a FEATURE

For a `FEATURE` to be provided by a `board` it must meet 2 criteria, and for
`periph_%` and other _hw_ (hardware) related `FEATURES` it must follow a 3rd criteria.

- Needs the "hardware" or BSP support (toolchain, build system, flasher, etc.)
  - e.g.: `stm32l152re` has an SPI peripheral
    `riotboot` needs to be able to link and flash at an offset
- Needs support in RIOT, an implementation of an api to interact with the _hw_
  - e.g.: `cpu/stm32/periph/spi.c` is implemented for `stm32l1`
    `riotboot` needs an implementation of `cpu_jump_to_image`
- Wiring between the _cpu/soc_(system on a chip) a _bus_ and other _cpu_/_hw_ components.
  - e.g.: `nucleo-l152re/include/periph_conf.h` specified wiring between `PORT_Ax`
    and `SPI1`

### All the FEATURES\_%

- `FEATURES_PROVIDED` are available hardware (including BSP) features
  (e.g.:`periph_hwrng`, `periph_uart`) or characteristics (e.g:`arch_32bits`) of
  a board.

- `FEATURES_CONFLICT` are a series of `FEATURES` that can't be used at the same
  time for a particular `BOARD`. Each entry has the form `feature1:feature2`.
  The rationale for a conflict is given in the variable
  `FEATURES_CONFLICT_MSG_feature1_feature2` (the `:` replaced by `_`) and is
  only printed when that specific conflict occurs, e.g.:

  ```make
  FEATURES_CONFLICT += periph_rtc:periph_rtt
  FEATURES_CONFLICT_MSG_periph_rtc_periph_rtt := "The RTC and RTT map to the same hardware peripheral."
  ```

- `FEATURES_REQUIRED` are `FEATURES` that are needed by a `MODULE` or `APPLICATION`
  to work.

- `FEATURES_OPTIONAL` are "nice to have" `FEATURES`, not needed but useful. If
  available they are always included.

- `FEATURES_REQUIRED_ANY` are `FEATURES` of which (at least) one of
  is needed by a `MODULE` or `APPLICATION`. Alternatives are separated by
  a pipe (`|`) in order of preference, e.g.:
  `FEATURES_REQUIRED_ANY += arch_avr8|arch_native` if both are provide then
  `arch_avr8` will be used.

- `FEATURES_BLACKLIST` are `FEATURES` that can't be used by a `MODULE` or `APPLICATION`.
  They are usually used for _hw_ characteristics like `arch_` to easily resolve
  unsupported configurations for a group.

- `FEATURES_USED` are the final list of `FEATURES` that will be used by an `APPLICATION`

### Where to define FEATURES\_%

- `FEATURES_PROVIDED`, `FEATURES_CONFLICT` and `FEATURES_CONFLICT_MSG_%` are
  defined in `Makefile.features`

- `FEATURES_REQUIRED`, `FEATURES_OPTIONAL`, `FEATURES_REQUIRED_ANY`,
  and `FEATURES_BLACKLIST` are defined by the application `Makefile`
  (`examples/%/Makefile`, `tests/%/Makefile`, etc.) or in `Makefile.dep`

## CPU/CPU_MODEL

`CPU` and `CPU_MODEL` refer to the _soc_ or _mcu_ (microcontroller)
present in a `BOARD`. The variables `CPU`, `CPU_FAM`, etc. are just arbitrary groupings
to avoid code duplication. How this grouping is done depends on every implementation
and the way each manufacturer groups there products.

These variables allows declaring the `FEATURES` that the _mcu/soc_ provides as well
as resolving dependencies.

`FEATURES` provided by a `CPU/CPU_MODEL` should not depend on the wiring of a
specific `BOARD` but be intrinsic to the _soc/mcu_.

A `CPU/CPU_MODEL` might support `FEATURES` that will depend on the `BOARD` wiring,
e.g.: bus (`uart`, `spi`) mappings. In this cases the `FEATURE` should be provided
by the `BOARD.`

## BOARD

In RIOTs build-system, a `BOARD` is a grouping of:

- _soc/mcu_ (`CPU/CPU_MODEL`)
  - e.g.: `b-l072z-lrwan1` `stm32l072cz`
- _sensor/actuators_ (buttons and leds included) (`drivers`)
  - e.g.: `b-l072z-lrwan1` leds and buttons
- _radios_, _ethernet_, etc. devices (`drivers`)
  - e.g.: `b-l072z-lrwan1` `sx1276`
- _programming/debugging_ tools
  - e.g.: `b-l072z-lrwan1` `stlink`
- configuration mapping cpu support capabilities to availability
  - e.g.: `b-l072z-lrwan1` `periph_conf.h`, `gpio_params`

A `board` can have all the required `FEATURES` to interact with a radio or
sensor/actuator, but it doesn't necessarily provide that `FEATURE`.

e.g.: - `samr21-xpro` provides a `at86rf233` radio as well as the necessary
`periph_*` features. - `nucleo-*` provide all `periph_*` features to use `sx1272`, and
even a default configuration for the `SX1272MB2xA` shield, but not
doesn't provide the radio.

If a `board` in `$(RIOTBASE)/boards` is connected to a radio shield, sensors,
actuators, etc. then it is a different `board` than the one provided by default.
Whenever you need to have a device mapping (in linux-arm, it would require
a different device tree), then it is a different board and would need a
different `board/periph_conf`.

A `nucleo-*` with a `SX1272MB2xA` is a different board in RIOT sense.

_note_: if `devicetree` is implemented this concept will change.

## Printing Infos, Warnings and Error Messages

Many Makefiles perform checks of parameters, variables and other settings
during the build process to ensure a proper operation. To inform and help the
user, these messages are printed to the terminal.

The CI (Continuous Integration) and other scripts used during build process and
deployment of RIOT interpret the output of Make printed to `stdout`.
This output is used to determine if a compilation was successful or how big the
compiled binary file is.
To avoid confusing these scripts, informative messages and colored warnings and
errors should be printed to `stderr` instead.

To make printing colored messages easy, the helper functions defined in
`$(RIOTBASE)/makefiles/color.inc.mk` can and should be used.
Generally you have to distinguish between two function types: One can be used
during the initial phase of the Make process and the other one can be used in
recipes. The latter has to be prefixed with `sh_`.

```makefile
# Remember to include the Makefile that defines the helpers!
include $(RIOTBASE)/makefiles/color.inc.mk

# During the execution of the Makefile, you have to use `echoinfo`, `echowarn`,
# ...
ifeq (,$(filter periph_spi,$(FEATURES_USED)))
  $(call echoerr,("Can\'t proceed with the build!"\
                  "The feature \"periph_spi\" is required for this"\
                  "operation. \(You can add it to FEATURES_REQUIRED.\)"))
endif

# You can colorize parts of your text with the `c_red`, `c_yellow`, `c_green`
# and `c_purple` functions, but be aware that this can become difficult to write.
# If you want to have white text, always start with `echoinfo`.
ifneq (,$(DEPRECATED_MODULES_USED))
  $(call echoinfo,($(call c_red,"Deprecated modules are in use:")\
                   "$(DEPRECATED_MODULES_USED)"))
endif

# In recipes you have to use the `sh_` prefixed functions.
clean:
  $(call sh_echowarn,("Deleting all your data now!"))
```

:::note
You can not use `\n` or other control sequences in your text!

Apostrophes `'`, quotation marks `"` and brackets `()` have to be escaped:
`\'`, `\"`, `\(`, `\)`.
:::

### Available Functions
 - `echoinfo` - Prints information in white text to the terminal.
 - `echowarn` - Prints warnings in yellow text to the terminal. Warnings should
  be used for everything that does not break the build.
 - `echoerr`  - Prints errors in red text to the terminal. Errors should be
  used for everything that compromises the build process or the resulting binary.
 - `echored`  - Prints in red text.
 - `echoyellow` - Prints in yellow text.
 - `echogreen` - Prints in green text.
 - `echopurple` - Prints in purple text.
 - `sh_echoinfo` - Same as `echoinfo`, but to be used in recipes.
 - `sh_...`
 - `c_red`, `c_yellow`, `c_green`, `c_purple` - Colorize part of a message.

## Variables Declaration Guidelines

This section contains basic guidelines about `make` variable declaration, it
summarizes some of the pros and cons as well as specifies good and bad patterns
in our build system. You might want to refer to `gnu make` documentation
regarding these subjects.

### Avoid Unnecessary Export

```makefile
export OUTPUT = $(shell some-command)
```

Exporting a variable means it will be evaluated on every `target` call, which
slows down the build system. Always avoid exporting a variable if unneeded.

If an export is actually needed by a `sub-make` then export the variable only for
the needed targets using `target-export-variables` (more in
`makefiles/utils/variables.mk`).

Exported variables ("global variable") are hard to remove, specially when badly
documented. If no one knows why it's there and no one knows where it can be used
then no one knows if it's safe to remove since it's present for every target.
This is why global variables need clear documentation.

[gnumake doc](https://www.gnu.org/software/make/manual/html_node/Variables_002fRecursion.html)

### Prefer Built-in Alternatives Over $(shell)

Every `$(shell ...)` call spawns a subprocess. This is slow compared to `make`
built-in functions. The cost multiplies quickly when the call is placed in a
recursively expanded variable (`=`) that gets expanded many times, or in a
variable that is evaluated during parsing rather than only when its result is
actually needed.

Before using a `$(shell ...)` call, check whether one of the following
alternatives already covers the case:

- Use `$(notdir ...)` instead of `$(shell basename ...)` to strip the
  directory part of a path. Both produce the same result for the paths used
  in the build system, but `$(notdir)` does not spawn a subprocess. Use
  `$(basename $(notdir ...))` if you also need to strip the suffix.

- Use `command -v` instead of `which` inside a `$(shell ...)` call, e.g.
  `$(shell command -v $(TOOL) 2> /dev/null)`. `command -v` is a shell
  built-in, so this avoids spawning an additional process for `which`, and it
  works on systems where `which` is not installed. A `$(shell ...)` call is
  still required, since `make` has no built-in way to search the file system
  for an executable.

- Use the string and version helper functions defined in
  `makefiles/utils/strings.mk`, such as `lowercase`, `uppercase`, `chars_from`,
  `chars_upto`, `split_chars`, `version_is_greater`,
  `version_is_greater_or_equal` and `max_number`. These helper functions
  replace the need of piping a value through `tr`, `sed`, `awk`, or `cut`.
  These functions are implemented with `make` built-ins only  (`$(subst)`,
  `$(filter)`, `$(sort)`, etc.).

If a `$(shell ...)` call cannot be avoided, for example because it needs to
run an external tool or the actual file system, follow the memoization
guidance below to prevent it from being executed more than once.

### Make Toolchain Checks Overridable

Some `$(shell ...)` calls probe the toolchain, for example to find out whether
the compiler accepts a certain flag. Such a check runs the compiler, which
takes tens of milliseconds, while its result only depends on the toolchain and
not on the application that is being built. For a single build, the impact is
negligible, but it adds up when building many applications in a row.

To optimize this, every toolchain check should be overridable from the
environment. This way, the result of a check can be injected from the
environment.

Instead of this:

```makefile
ifeq ($(shell $(CC) -std=c11 -E - 2>/dev/null >/dev/null </dev/null ; echo $$?),0)
  CFLAGS += -std=c11
endif
```

Use this:

```makefile
CC_SUPPORTS_STD_C11 ?= $(shell $(CC) -std=c11 -E - 2>/dev/null >/dev/null </dev/null && echo 1 || echo 0)
TOOLCHAIN_CAPABILITY_VARS += CC_SUPPORTS_STD_C11

ifeq (1,$(CC_SUPPORTS_STD_C11))
  CFLAGS += -std=c11
endif
```

A special target `make info-toolchain-capabilities` will print `key=value`
pairs for the toolchain capabilities that were detected. The continuous
integration system will cache this once per BOARD/TOOLCHAIN combination, and
point `TOOLCHAIN_CAPABILITIES_MK` at the cached file for subsequent builds of
that combination. `makefiles/info.inc.mk` includes that file, if set, before
any of the checks run, so they are skipped in favor of the cached values.
Local builds will not be affected.

An example output of
`BOARD=slstk3701a make info-toolchain-capabilities -C examples/basic/default --no-print-directory`:

```
PREFIXED_GDB_AVAILABLE=0
LINKER_SUPPORTS_NOWARNRWX=1
CC_SUPPORTS_STD_C11=1
CC_SUPPORTS_STD_CXX14=1
LINKER_SUPPORTS_NOEXECSTACK=1
LINKER_SUPPORTS_NANO_SPECS=1
NEWLIB_NANO_NEEDS_SHORT_WCHAR=0
```

### Use Memoized for Variables Referencing a Function or Command

#### Recursively Expanded Variable

```makefile
OUTPUT = $(shell some-command $(ANOTHER_VARIABLE))
```

- When using `=` the value of the variable is only declared, but not set,
  therefore the variable will only be evaluated when expanded (used) somewhere
  in the makefile. If `$(OUTPUT)` is never expanded, `some-command`
  is never executed and `ANOTHER_VARIABLE` not expanded.

- All variables or functions referenced by the declared variable will will be
  evaluated every time the variable is expanded.
  In the example `some-command` is executed every time `OUTPUT` is expanded, same for
  `ANOTHER_VARIABLE`. If `some-command` is slow this introduced unneeded overhead.

- If the variable expansion doesn't involve evaluating a function the overhead
  is none.

#### Simply Expanded Variable

```makefile
OUTPUT := $(shell some-command $(ANOTHER_VARIABLE))
```

- When using `:=` the value is only expanded once, expanding any reference to
  other variables or functions. If `OUTPUT` is always used at least once and
  evaluates a costly function (`some command`) then use `:=`.

- When using `:=` the variable will be evaluated even if not needed, which
  introduces unnecessary delay, in particular `some command` or functions
  evaluated by `ANOTHER_VARIABLE` are slow.
  It can also cause a failure in a worst-case scenario (think what happens if a
  tool is defined with `:=` but you don't have the tool and you don't need it either).

- The values of variables declared with `:=` depend on the order of definition.

#### Memoized

```makefile
OUTPUT = $(call memoized,OUTPUT,$(shell some-command))
```

- `memoized` is a RIOT defined function that combines characteristics from
  both `=` and `:=`.
  The variable expansion will be deferred until its first usage, but further
  usage will consider it as a simply expanded variable, so it will use the already
  evaluated value. In the example `some-command` would be executed once or not
  at all (more in `makefiles/utils/variables.mk`).

[gnumake doc](https://www.gnu.org/software/make/manual/html_node/Flavors.html)

### Additional Documentation

- Deferred vs. simple expansion: http://make.mad-scientist.net/deferred-simple-variable-expansion/
- Tracking issue: [#10850](https://github.com/RIOT-OS/RIOT/issues/10850)
