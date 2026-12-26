// Standard Libraries
#include <atomic>
#include <cstdio>
#include <cstring>

// offered by base RIOT
#include "board.h"
#include "ztimer.h"
#define ENABLE_DEBUG 0
#include "debug.h"
#include "shell.h"

// offered by RIOT Packages
#include "RadioLib.h"

// Offered by Libmeshtasticleaf
#include "MeshTypes.h"
#include "libmeshtastic_leaf.h"
#include "meshtastic/leafdata.pb.h"
#include "pb_decode.h"

// Offered by glue codes
#include "Arduino.h"

// offered by application layer
#include "CredentialManager.h"
#include "RadioLibWrapper.h"

// Fill both in from the other node. The number is not free: it is the CRC-32
// of the key, which lookupPublicKey() below checks.
struct RemoteNode {
    uint32_t nodeNum;
    uint8_t publicKey[32];
};
/**
L's Public Key
2026-12-22 22:26:06,001 # BD CD 75 D2 84 35 90 41
2026-12-22 22:26:06,003 # FC A5 3E 6B 2C BE BE 5E
2026-12-22 22:26:06,006 # 31 20 50 95 38 58 B9 BD
2026-12-22 22:26:06,008 # A0 22 76 7B F6 6B 09 2C
0xC2C674DC

I's Public Key
2026-12-19 13:30:33,659 # A2 5C 31 94 9A 02 FA 0A
2026-12-19 13:30:33,662 # 90 C4 64 DB B2 A3 8A ED
2026-12-19 13:30:33,664 # 62 D0 F8 30 5D 03 00 69
2026-12-19 13:30:33,667 # 3D 92 82 88 E9 EB 49 21
0x7D584AA9
*/
//change public key here
RemoteNode board_l = { 0xC2C674DC,
                       { 0xBD, 0xCD, 0x75, 0xD2, 0x84, 0x35, 0x90, 0x41, 0xFC, 0xA5, 0x3E,
                         0x6B, 0x2C, 0xBE, 0xBE, 0x5E, 0x31, 0x20, 0x50, 0x95, 0x38, 0x58,
                         0xB9, 0xBD, 0xA0, 0x22, 0x76, 0x7B, 0xF6, 0x6B, 0x09, 0x2C } };
RemoteNode board_i = { 0x7D584AA9,
                       { 0xA2, 0x5C, 0x31, 0x94, 0x9A, 0x02, 0xFA, 0x0A, 0x90, 0xC4, 0x64,
                         0xDB, 0xB2, 0xA3, 0x8A, 0xED, 0x62, 0xD0, 0xF8, 0x30, 0x5D, 0x03,
                         0x00, 0x69, 0x3D, 0x92, 0x82, 0x88, 0xE9, 0xEB, 0x49, 0x21 } };
RemoteNode knownNodes[] = { board_l, board_i };

const int numKnownNodes = sizeof(knownNodes) / sizeof(knownNodes[0]);

static libmeshtastic_leaf::libmeshtastic_leaf mesh;
static libmeshtastic_leaf::RadioConfig radio_config;
static libmeshtastic_leaf::MeshConfig mesh_config;
static unsigned long lastSendTime = 0;

static char shell_stack[THREAD_STACKSIZE_MAIN];
static char line_buf[SHELL_DEFAULT_BUFSIZE];
static std::atomic<bool> listening{ true };

// Supplies a sender's public key when decrypting. A node number is the CRC-32
// of the key, so a table entry that disagrees is wrong and must not be used.
static bool lookupPublicKey(uint32_t nodeNum, uint8_t pubKey[32])
{
    for (int i = 0; i < numKnownNodes; i++) {
        if (knownNodes[i].nodeNum != nodeNum) {
            continue;
        }
        if (!libmeshtastic_leaf::MeshCryptoPKI::isUsablePublicKey(knownNodes[i].publicKey)) {
            printf("public is not useable.\n");
            return false;
        }
        uint32_t derived_nodeNum =
            libmeshtastic_leaf::MeshNodeId::nodeNumFromPublicKey(knownNodes[i].publicKey, 32);
        if (derived_nodeNum != nodeNum) {
            printf(
                "Table entry rejected. the derived nodenum from public key is %02lX. expected: %02lX\n",
                (long)derived_nodeNum, (long)nodeNum);
            return false;
        }
        memcpy(pubKey, knownNodes[i].publicKey, 32);
        return true;
    }
    printf("Unknown PKI sender: 0x");
    printf("%02X\n", (unsigned int)nodeNum);
    return false;
}

static int cmd_mt(int argc, char **argv)
{
    switch (argc) {
    case 2: {
        if (argv[1][0] == '#') {
            printf("Usage: #NODEID message\n");
            return 1;
        }
        if (argv[1][0] == '@') {
            printf("Usage: @NODEID message\n");
            return 1;
        }
        if (strcmp(argv[1], "wipe") == 0) {
            printf("Wiping credentials and generating new key pair...\n");
            meshtastic_creds_t creds = {};
            mesh.generateKeyPair(creds.pub_key, creds.priv_key);
            creds.listening = listening.load();
            CredentialManager::save_creds(creds);
            printf("Saved new credentials to EEPROM:\n");
            Misc::printHex(creds.pub_key, 32);
            mesh.setMyPublicKey(creds.pub_key);
            mesh.setMyPrivateKey(creds.priv_key);
            memset(&creds, 0, sizeof(creds)); // Clear private key from memory after use
            return 0;
        }
        if (strcmp(argv[1], "toggle") == 0) {
            const bool newListening = !listening.load();
            listening.store(newListening);
            meshtastic_creds_t creds = {};
            CredentialManager::load_creds(&creds);
            creds.listening = newListening;
            CredentialManager::save_creds(creds);
            printf("Auto-listen mode: %s\n", newListening ? "ON" : "OFF");
            return 0;
        }
        printf("Broadcasting: %s\n", argv[1]);
        uint32_t id = mesh.sendText(argv[1]);
        if (id != 0) {
            printf("Sent! ID: 0x");
            printf("%lX\n", (unsigned long)id);
            return 0;
        }
        else {
            printf("Send failed!\n");
            return 1;
        }
        break;
    } // case 2
    case 3: {
        const char *destination_node = argv[1];
        const char *message = argv[2];

        if (destination_node[0] == '#') {
            uint32_t destNode = strtoul(destination_node + 1, NULL, 16);
            if (destNode != 0 && strlen(message) > 0) {
                const uint8_t *remotePubKey = nullptr;
                for (int i = 0; i < numKnownNodes; i++) {
                    if (knownNodes[i].nodeNum == destNode) {
                        remotePubKey = knownNodes[i].publicKey;
                        break;
                    }
                }
                if (remotePubKey == nullptr) {
                    printf("No public key for node 0x");
                    printf("%lX\n", (unsigned long)destNode);
                    return 1;
                }
                printf("PKI encrypting to 0x");
                printf("%lX\n", (unsigned long)destNode);
                printf(": ");
                printf("%s\n", message);

                uint32_t id = mesh.sendTextPKI(message, destNode, remotePubKey);
                if (id != 0) {
                    printf("Sent! ID: 0x");
                    printf("%lX\n", (unsigned long)id);
                    return 0;
                }
                printf("Send failed!\n");
                return 1;
            }
            printf("Usage: #NODEID message\n");
            return 1;
        } // destination_node[0] == '#'

        if (destination_node[0] == '@') {
            uint32_t destNode = strtoul(destination_node + 1, NULL, 16);
            if (destNode != 0 && strlen(message) > 0) {
                printf("Sending to 0x");
                printf("%lX", (unsigned long)destNode);
                printf(": ");
                printf("%s\n", message);
                uint32_t id = mesh.sendText(message, destNode);
                if (id != 0) {
                    printf("Sent! ID: 0x");
                    printf("%lX\n", (unsigned long)id);
                    return 0;
                }
                printf("Send failed!\n");
                return 1;
            }
            printf("Usage: @NODEID message\n");
            return 1;
        } // destination_node[0] == '@'
        break;
    } // case 3
    default:
        break;
    } // switch case
    printf("Commands:\n");
    printf("  mt <message>         - Broadcast (channel encrypted)\n");
    printf("  mt @NODEID <message> - Direct message (channel encrypted)\n");
    printf("  mt #NODEID <message> - PKI encrypted message\n");
    printf("  mt wipe              - Wipe credentials and generate new key pair\n");
    printf("  mt toggle            - Toggle auto-listen mode\n");
    return 1;
}

static const shell_command_t commands[] = { { "mt", "meshtastic shell", cmd_mt } };

static void *shell_thread(void *arg)
{
    (void)arg;
    shell_run(commands, line_buf, SHELL_DEFAULT_BUFSIZE);
    return NULL;
}

static bool is_broadcast_packet(const libmeshtastic_leaf::MeshPacket &incoming_packet)
{
    meshtastic_User parsed = { 0 };
    pb_istream_t stream = pb_istream_from_buffer(incoming_packet.payload,
                                                 incoming_packet.payloadLen);

    bool result = pb_decode(&stream, meshtastic_User_fields, &parsed);
    if (result) {
        printf("Received broadcast from 0x%lX\n", (long unsigned int)incoming_packet.header.from);
        printf("Long Name: %s\n", parsed.long_name);
        printf("Short Name: %s\n", parsed.short_name);
        printf("Public Key: ");
        Misc::printHex(parsed.public_key.bytes, parsed.public_key.size);
        printf("Is Licensed: %s\n", parsed.is_licensed ? "true" : "false");
        printf("Role: %d\n", parsed.role);
        printf("Is Unmessagable: %s\n", parsed.is_unmessagable ? "true" : "false");
    }
    return result;
}
/**
 * @brief LEDs
 1: yellow
 2: blue
 3: red
 *
 */
static void led_failure(void)
{
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED3_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED3_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED3_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED3_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
}

static void led_success(void)
{
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED2_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED2_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED2_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED2_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
}

static void led_info(void)
{
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED1_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED1_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED1_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
    LED1_TOGGLE;
    ztimer_sleep(ZTIMER_MSEC, 250);
}

int main(void)
{
    // Sleep so that we do not miss this message while connecting
    ztimer_sleep(ZTIMER_SEC, 1);
    puts("Starting meshtastic leaf on RIOT-OS");
    printf("You are running RIOT on a(n) %s board. CPU is %s.\n", RIOT_BOARD, RIOT_CPU);

    // configure radio and meshconfig
    radio_config.region = libmeshtastic_leaf::RegionCode::REGION_EU_868;
    radio_config.preset = libmeshtastic_leaf::PRESET_LONG_FAST;
    mesh_config.radio = radio_config;
    mesh_config.hopLimit = 3;
    printf("Meshtastic config is set.\n");

    meshtastic_creds_t creds = {};
    // setup credentials
    if (!CredentialManager::load_creds(&creds)) {
        printf("No credentials found. Generating new key pair...\n");
        mesh.generateKeyPair(creds.pub_key, creds.priv_key);
        creds.listening = listening.load();
        CredentialManager::save_creds(creds);
        printf("Saved new credentials to EEPROM:\n");
        Misc::printHex(creds.pub_key, 32);
    }
    else {
        printf("Loaded credentials from EEPROM.\n");
        listening.store(creds.listening);
    }
    printf("Your PUBLIC key (share this with other nodes):\n");
    Misc::printHex(creds.pub_key, sizeof(creds.pub_key));
    mesh.setMyPublicKey(creds.pub_key);
    mesh.setMyPrivateKey(creds.priv_key);
    printf("Meshtastic node number: 0x%lX\n", (long)mesh.getNodeNum());
    memset(&creds, 0, sizeof(creds)); // Clear private key from memory after use

    // setup other meshtastic configs
    mesh.setOwner("RIOT-OS", "RIOT");
    printf("owner is set.\n");
    mesh.onReceivePKI(lookupPublicKey);
    printf("callback function is set.\n");

    RadioLibWrapper *external_radio = new RadioLibWrapper();
    PhysicalLayer *riot_radio = external_radio->getPhysicalLayer();
    if (riot_radio == nullptr) {
        printf("Radio is nullptr. Exiting.\n");
        return 1;
    }
    printf("Radio initialized successfully.\n");
    // start meshtastic
    if (!mesh.begin(mesh_config, riot_radio)) {
        printf("Meshtastic initialization failed.\n");
        return 1;
    }
    printf("Meshtastic initialized.\n");
    mesh.setDefaultChannel();
    printf("Channel is Set.\n");

    printf("Waiting for next packets...\n");
    LED1_TOGGLE;

    kernel_pid_t my_thread;
    my_thread = thread_create(shell_stack, sizeof(shell_stack), THREAD_PRIORITY_MAIN - 1, 0,
                              shell_thread, (void *)commands, "my_thread");

    printf("Auto-listen mode: %s\n", listening.load() ? "ON" : "OFF");
    bool turn = true;
    while (1) {
        // receive packets
        mesh.update();
        if (listening.load()) {
            if (mesh.available()) {
                LED1_TOGGLE;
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
                    if (!is_broadcast_packet(packet)) {
                        led_success();
                        printf("Payload: ");
                        Misc::printHex(packet.payload, packet.payloadLen);
                        // Convert the payload to a string
                        char *payload_str = new char[packet.payloadLen + 1];
                        memcpy(payload_str, packet.payload, packet.payloadLen);
                        payload_str[packet.payloadLen] = '\0';
                        printf("as a text: %s\n", payload_str);
                        delete[] payload_str;
                    }
                    else {
                    }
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
                    led_failure();
                    break;
                case libmeshtastic_leaf::ReceiveResult::PKI_KEY_UNKNOWN:
                    printf(
                        "Received packet is PKI encrypted, but the sender's public key is unknown.\n");
                    led_info();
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
                LED1_TOGGLE;
            }
        }
        else {
            if (turn) {
                mesh.sendTextPKI("Hi there, L board. ", board_l.nodeNum, board_l.publicKey);
                printf("Sent PKI message to node 0x%lX\n", (long)board_l.nodeNum);
            }
            else {
                //TODO sending this mesage leads to error
                mesh.sendTextPKI("Hi there, I board. ", board_i.nodeNum, board_i.publicKey);
                printf("Sent PKI message to node 0x%lX\n", (long)board_i.nodeNum);
            }
            turn = !turn;
            ztimer_sleep(ZTIMER_MSEC, 5000);
        }
    }
}
