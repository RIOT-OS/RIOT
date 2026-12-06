// Standard Libraries
#include <MeshTypes.h>
#include <stdio.h>
#include <string>

// offered by RIOT
#include "board.h"
#include "radiolib_riotos.h"
#include "radiolib_riotos_params.h"
#include "ztimer.h"

// Offered by RadioLib
#include <RadioLib.h>

// Offered by Libmeshtasticleaf
#include "libmeshtastic_leaf.h"

libmeshtastic_leaf::libmeshtastic_leaf mesh;
libmeshtastic_leaf::RadioConfig radioConfig;
libmeshtastic_leaf::MeshConfig config;

int main(void)
{
    /* Sleep so that we do not miss this message while connecting */
    ztimer_sleep(ZTIMER_SEC, 1);

    /**
    millis() can be defined as ztimer_now(ZTIMER_MSEC), be sure to include "ztimer.h"
    */
    puts("Starting meshtastic leaf on RIOT-OS");
    printf("You are running RIOT on a(n) %s board. CPU is %s.\n", RIOT_BOARD, RIOT_CPU);
    // or initialize HAL using RIOT's HAL
    // spi_t some_spi = SX127X_PARAM_SPI; // Resolve to SPI_DEV(?). For default use
    // CONFIG_RADIOLIB_SPI spi_clk_t spi_clock = CONFIG_RADIOLIB_SPI_CLK; // Resolve to
    // SPI_CLK_1MHZ. For default use
    //                                                // CONFIG_RADIOLIB_SPI_CLK
    // RiotHal hal(some_spi, spi_clock);
    // printf("RadioLib HAL initialized.\n");

    // uint32_t cs = CONFIG_RADIOLIB_SPI_NSS;
    // uint32_t irq = CONFIG_RADIOLIB_IRQ;
    // uint32_t rst = CONFIG_RADIOLIB_RESET;
    // uint32_t gpio = CONFIG_RADIOLIB_GPIO;
    // Module module(&hal, cs, irq, rst, gpio);
    // printf("Radio Module initialized.\n");
    // SX1276 radio(&module);

    // radio band: is application specific
    // spread factor: higher -> range but higher time on air. More infos in loratools.nl
    //  patch can be an idea if the version of radio changes

    // int st = radio.begin();
    // if (st != RADIOLIB_ERR_NONE) {
    //     printf("Radio initialization failed, code %d\n", st);
    //     return 1;
    // }
    // printf("SX1276 Radio initialized.\n");
    // radio.setCRC(2);
    // radio.setCurrentLimit(100.0F); // TODO: look the radio datasheet
    // printf("Radio settings applied.\n");

    radioConfig.region = libmeshtastic_leaf::RegionCode::REGION_EU_433; // config.hopLimit = 3;
    config.radio = radioConfig;
    printf("Meshtastic config is set.\n");

    // setup keys
    uint8_t publicKey[32], privateKey[32];
    if (!libmeshtastic_leaf::libmeshtastic_leaf::generateKeyPair(publicKey, privateKey)) {
        printf("Meshtastic key generation failed.\n");
        return 1;
    }
    printf("Meshtastic keys generated.\n");

    mesh.setMyPublicKey(publicKey);
    mesh.setMyPrivateKey(privateKey);
    printf("Meshtastic keys set.\n");

    mesh.setOwner("RIOT-OS", "RIOT");

    // start meshtastic
    if (!mesh.begin(config, radiolib_radio)) {
        printf("Meshtastic initialization failed.\n");
        return 1;
    }
    mesh.setDefaultChannel();
    printf("Meshtastic initialized.\n");
    printf("Meshtastic node number: %lx\n", (long)mesh.getNodeNum());
    LED1_TOGGLE;
    printf("Waiting for next packets...\n");
    // mesh.setNodeInfoInterval(2);
    while (1) {
        mesh.update();
        if (mesh.available()) {
            printf("mesh is available!\n");
            libmeshtastic_leaf::MeshPacket packet;
            libmeshtastic_leaf::ReceiveResult result = mesh.receive(packet);
            switch (result) {
            case libmeshtastic_leaf::ReceiveResult::OK: {
                printf("--- Received Packet ---\n");
                printf("From: 0x%lx\n", (long unsigned int)packet.header.from);
                printf("To: 0x%lx\n", (long unsigned int)packet.header.to);
                printf("Port: %d\n", packet.portNum);
                printf("RSSI: %d dBm\n", packet.rxRssi);
                printf("SNR: %.2f dB\n", packet.rxSnr);
                printf("Payload: ");
                for (int i = 0; i < packet.payloadLen; i++) {
                    printf("%x", packet.payload[i]);
                }
                printf("\n");
                break;
            }
            default:
                printf("Receive failed with code %d\n", (int)result);
                break;
            }
            printf("Waiting for next packets...\n");
        }
    }
}
