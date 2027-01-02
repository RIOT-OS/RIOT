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
2027-01-01 13:26:56,302 # DA BA A4 7E 7C D2 63 84 
2027-01-01 13:26:56,304 # 57 57 70 8F C7 F7 D7 23 
2027-01-01 13:26:56,307 # 72 76 4A E0 2E DB E4 A2 
2027-01-01 13:26:56,310 # 35 6E 52 61 3F DF 01 04 
2027-01-01 13:26:56,311 # Hex length: 32
2027-01-01 13:26:56,534 # Meshtastic node number: 0x6BEA8CFA

I's Public Key
2027-01-01 13:27:37,977 # E6 8E AD 98 09 EA 55 84 
2027-01-01 13:27:37,980 # 9F 80 99 90 95 49 B4 6B 
2027-01-01 13:27:37,982 # 49 41 51 A5 54 AD 85 62 
2027-01-01 13:27:37,984 # 30 73 9C 1A 4D EB 6A 6C 
2027-01-01 13:27:37,986 # Hex length: 32
2027-01-01 13:27:38,209 # Meshtastic node number: 0xB86FC3FB
*/
// change public key here
RemoteNode board_l = { 0x6BEA8CFA,
                       { 0xDA, 0xBA, 0xA4, 0x7E, 0x7C, 0xD2, 0x63, 0x84, 0x57, 0x57, 0x70,
                         0x8F, 0xC7, 0xF7, 0xD7, 0x23, 0x72, 0x76, 0x4A, 0xE0, 0x2E, 0xDB,
                         0xE4, 0xA2, 0x35, 0x6E, 0x52, 0x61, 0x3F, 0xDF, 0x01, 0x04 } };
                         
RemoteNode board_i = { 0xB86FC3FB,
                       { 0xE6, 0x8E, 0xAD, 0x98, 0x09, 0xEA, 0x55, 0x84, 0x9F, 0x80, 0x99,
                         0x90, 0x95, 0x49, 0xB4, 0x6B, 0x49, 0x41, 0x51, 0xA5, 0x54, 0xAD,
                         0x85, 0x62, 0x30, 0x73, 0x9C, 0x1A, 0x4D, 0xEB, 0x6A, 0x6C } };
static RemoteNode knownNodes[] = { board_l, board_i };

#ifdef NATIVE
#  define LED3_TOGGLE
#  define LED2_TOGGLE
#endif

const int numKnownNodes = sizeof(knownNodes) / sizeof(knownNodes[0]);

static libmeshtastic_leaf::libmeshtastic_leaf mesh;
static libmeshtastic_leaf::RadioConfig radio_config;
static libmeshtastic_leaf::MeshConfig mesh_config;
static unsigned long lastSendTime = 0;

static char shell_stack[THREAD_STACKSIZE_MAIN];
static char line_buf[SHELL_DEFAULT_BUFSIZE];
static std::atomic<bool> listening{ false };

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
            printf("Meshtastic node number: 0x%lX\n", (long)mesh.getNodeNum());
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
    }
    else {
        printf("Loaded credentials from EEPROM.\n");
        listening.store(creds.listening);
    }
    printf("Your PUBLIC key (share this with other nodes):\n");
    Misc::printHex(creds.pub_key, sizeof(creds.pub_key));
    printf("Your PRIVATE key (keep this secret!):\n");
    Misc::printHex(creds.priv_key, sizeof(creds.priv_key));
    mesh.setMyPublicKey(creds.pub_key);
    mesh.setMyPrivateKey(creds.priv_key);
    printf("Meshtastic node number: 0x%lX\n", (long)mesh.getNodeNum());
    memset(&creds, 0, sizeof(creds)); // Clear private key from memory after use

    // setup other meshtastic configs
    mesh.setOwner("RIOT-OS", "RIOT");
    printf("owner is set.\n");
    mesh.onReceivePKI(lookupPublicKey);
    printf("callback function is set.\n");

#ifdef NATIVE
    PhysicalLayerMock *riot_radio = new PhysicalLayerMock();
#else
    RadioLibWrapper *external_radio = new RadioLibWrapper();
    PhysicalLayer *riot_radio = external_radio->getPhysicalLayer();
#endif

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
            uint32_t send_result = 0;
            printf("Sending PKI message to node 0x%lX\n", (long)board_i.nodeNum);
            // TODO sending this mesage leads to error
            send_result = mesh.sendTextPKI("Hi there, I board. ", board_i.nodeNum,
                                           board_i.publicKey);
            if (send_result == 0) {
                libmeshtastic_leaf::SendResult lastSendResult = mesh.getLastSendResult();
                printf("Send failed with error type: %d\n", (int)lastSendResult);
            }
            else {
                printf("Sent success.\n");
            }

            ztimer_sleep(ZTIMER_MSEC, 10000);
        }
    }
}
