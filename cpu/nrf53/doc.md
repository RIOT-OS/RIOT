@defgroup        cpu_nrf53 Nordic nRF53 MCU
@ingroup         cpu
@brief           Nordic nRF53 family of CPUs

## Overview

Nordic nRF53 family of CPUs

The nRF5340 has two cores: the application core (`nrf5340_app`) and the
network core (`nrf5340_net`), with the radio. RIOT runs on both, each with
its own firmware. The application core starts the network core with the
`nrf53_netcore` module, and both exchange messages with the `nrf53_ipc`
module, see @ref cpu_nrf53_ipc.
