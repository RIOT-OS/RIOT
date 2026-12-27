---
title: Things You Should Know About the CI
lastUpdated: 2017-12-11
---

## Introduction

For [continuous integration](http://en.wikipedia.org/wiki/Continuous_integration) we use [Murdock](https://github.com/kaspar030/murdock). You can reach it at http://ci.riot-os.org. Most jobs there are configured to react on merging PRs and some react on special comments by certain users in a PR, but other scenarios (building in intervals, etc) are possible to.

## Administration
### Administrators

CI is currently administered by

* Alexandre Abadie @aabadie
* Cenk Gündogan @cgundogan
* Sebastian Meilling @smlng
* Kaspar Schleiser @kaspar030

If there are questions, the CI team can be reached via mail to ci@riot-os.org.

### Setup

RIOT's Murdock configuration can be found [here](https://github.com/RIOT-OS/murdock-scripts).
The corresponding status Webpage is taken from [here](https://github.com/RIOT-OS/murdock-html).

### Common Procedures

#### Update the Docker-Container on all workers

0a. get your ssh key into murdock master (contact ci@riot-labs.de)

0b. start an autossh-session to murdock master

    $ autossh -M0 -f -C -N murdock

1. get list of murdock workers:

    `$ dwqm control -l`

2. pick one, shut it down (it will restart and pull the newest docker
   image)

    `$ dwqm control -s <name-of-one-worker>`

3. trigger a build, check if <name-of-one-worker> still builds correctly

4. restart all workers

    `$ dwqm control -s $(dwqm control -l)`

5. cross fingers
