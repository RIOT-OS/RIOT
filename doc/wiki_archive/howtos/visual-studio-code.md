---
title: Visual Studio Code Extension Riot-Code
lastUpdated: 2018-02-03
---

## Riot-Code

[Riot-Code](https://marketplace.visualstudio.com/items?itemName=attdona.riot) extension helps to setup quickly and easy a RIOT development environment for [Visual Studio Code](https://code.visualstudio.com/).

A working RIOT build environment is the only prerequisite. Just be sure that `make` command compiles successfully:

    RIOT-DIR-WITH-MAKEFILE> make BOARD=your-board # must run successfully

NOTE For Windows users: follow [these instructions](/wiki_archive/howtos/build-on-windows/) for setting up a conformant build environment.

### Getting Started

* Start Visual Studio Code and install [C/C++ extension](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) and [riot-code](https://marketplace.visualstudio.com/items?itemName=attdona.riot).

* Open RIOT directory `(File->Open Folder ...)`

* Configure the parameters according to your environment:

   * Select `File->Preferences->Settings...` or simply `Ctrl+,`
   * Type `riot` in the search box for getting the `RIOT-OS` section
   * Edit and save the parameters (pay attention to `board`, `compiler`, `build_dir`)

**Just for the first time**: `(Ctrl+Shift+P)` and run `Riot Init` command.

After a few seconds you will see two files in the file Explorer view:

1. `.vscode/tasks.json`
1. `.vscode/c_cpp_properties.json`

Congrats, Your workspace is ready!

`Task->Run Tasks...` and the `clean`, `build` and `flash` development commands are available.

`Ctrl+Shift+B` is the default shortcut for building.

### Contribute

[riot-code](https://github.com/attdona/riot-code) has just been born: it must be feeded with bugs, stars and wishes!
