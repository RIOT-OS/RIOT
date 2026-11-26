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

    radioConfig.region = libmeshtastic_leaf::RegionCode::REGION_EU_868;
    radioConfig.preset = libmeshtastic_leaf::PRESET_LONG_FAST;
    config.radio = radioConfig;
    printf("Meshtastic config is set.\n");

    mesh.setOwner("RIOT-OS", "RIOT");

    // start meshtastic
    if (!mesh.begin(config, radiolib_radio)) {
        printf("Meshtastic initialization failed.\n");
        return 1;
    }
    mesh.setDefaultChannel();
    printf("Meshtastic initialized.\n");
    printf("Meshtastic node number: %lx\n", (long)mesh.getNodeNum());
    // setup keys
    uint8_t publicKey[32], privateKey[32];
    if (!libmeshtastic_leaf::libmeshtastic_leaf::generateKeyPair(publicKey, privateKey)) {
        printf("Meshtastic key generation failed.\n");
        return 1;
    }
    printf("Meshtastic keys generated.\n");

    mesh.setMyPublicKey(publicKey);
    mesh.setMyPrivateKey(privateKey);
    memset(privateKey, 0, sizeof(privateKey)); // Clear private key from memory after use
    printf("Meshtastic keys set.\n");

    LED1_TOGGLE;
    printf("Waiting for next packets...\n");
    // mesh.setNodeInfoInterval(2);
    while (1) {
        mesh.update();
        if (mesh.available()) {
            libmeshtastic_leaf::MeshPacket packet;
            libmeshtastic_leaf::ReceiveResult result = mesh.receive(packet);
            LED1_TOGGLE;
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
                    printf("%02X ", packet.payload[i]);
                }
                printf("\n");
                printf("%s\n", (char *)packet.payload);

                break;
            }
            case libmeshtastic_leaf::ReceiveResult::NO_PACKET:
                printf("No packet available.\n");
                break;
            case libmeshtastic_leaf::ReceiveResult::CRC_ERROR:
                printf("Received packet has CRC error.\n");
                break;
            case libmeshtastic_leaf::ReceiveResult::DECRYPT_FAILED:
                printf("Decryption of received packet failed.\n");
                break;
            case libmeshtastic_leaf::ReceiveResult::PKI_KEY_UNKNOWN:
                printf(
                    "Received packet is PKI encrypted, but the sender's public key is unknown.\n");
                break;
            case libmeshtastic_leaf::ReceiveResult::INVALID_HEADER:
                printf("Received packet has an invalid header.\n");
                break;
            case libmeshtastic_leaf::ReceiveResult::TOO_SHORT:
                printf("Received packet is too short.\n");
                break;
            case libmeshtastic_leaf::ReceiveResult::TOO_LONG:
                printf("Received packet is too long.\n");
                break;
            default:
                printf("Receive failed with code %d\n", (int)result);
                break;
            }
            ztimer_sleep(ZTIMER_SEC, 1);
            LED1_TOGGLE;
            printf("Waiting for next packets...\n");
        }
    }
}
