---
title: Virtual Meeting on January 29, 2018
lastUpdated: 2018-01-30
---

## Agenda

1. Release bugs (see https://github.com/RIOT-OS/RIOT/projects/16)
2. Coding review guidelines (see PR #7087)
3. Documentation efforts (see https://github.com/RIOT-OS/RIOT/projects/17)

## Attendants
- Francisco Acosta
- Jose Alamos
- Koen Zandberg
- Sebastian Meiling
- Bas Stottelaar
- Emmanuel Baccelli

### 1. Release bugs:
- Put in the project only major issues, handle better the labels
- Better clasification of the bugs, add more columns

### 2. Coding review guidelines
- Add checkboxes for maintainers, so far:
    * Documentation
    * Architectural coherence
    * Functional tests
    * Code style
- It may need several ACKs if only one maintainer can't check all the boxes

### 3. Documentation
- Propose to move documentation for boards (support, configuration pin, etc) to doxygen. If agreed:
    * Propose a place where to put the resources (mostly images of the board, etc)
    * Take care of copyrights
    * Links to the images or actual images in the repo?
- Look at openthread.io
    * Jose will check which kind of tools they use to generate their webpage with documentation (likely doxygen).
