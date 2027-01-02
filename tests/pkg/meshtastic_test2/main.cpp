// Standard Libraries
#include <cstddef>
#include <cstdint>
#include <stdio.h>
#include <string>

// offered by RIOT
#include "Ed25519.h"
#include "ztimer.h"

// Arduino Libraries
#include "Curve25519.h"
#include "SHA256.h"
#include "XEdDSA.h"

// Offered by Libmeshtasticleaf
#include "MeshCrypto.h"
#include "MeshCryptoPKI.h"
#include "MeshEntropy.h"
#include "libmeshtastic_leaf.h"
#include "third_party/aes-ccm.h"

void printHex(const uint8_t *data, size_t len)
{
    for (size_t i = 0; i < 8; i++) {
        for (size_t j = 0; j < 8; j++) {
            if (i * 8 + j >= len) {
                break;
            }
            printf("%02x", data[i * 8 + j]);
        }
        printf("\n");
    }
}

using namespace libmeshtastic_leaf;

int main(void)
{
    /* Sleep so that we do not miss this message while connecting */
    ztimer_sleep(ZTIMER_SEC, 1);
    uint32_t start = ztimer_now(ZTIMER_MSEC);
    /**
    millis() can be defined as ztimer_now(ZTIMER_MSEC), be sure to include "ztimer.h"
    */
    printf("Starting meshtastic leaf on RIOT-OS\n");
    printf("You are running RIOT on a(n) %s board. CPU is %s.\n", RIOT_BOARD, RIOT_CPU);

    // Alice
    uint8_t alicePrivateKey[32], alicePublicKey[32];
    bool keypair_gen_ok_alice = MeshCryptoPKI::generateKeyPair(alicePublicKey, alicePrivateKey);

    if (!keypair_gen_ok_alice) {
        printf("Failed to generate keypair for Alice\n");
        assert(false && "");
    }
    MeshCryptoPKI pki_alice;
    pki_alice.setPrivateKey(alicePrivateKey);
    NodeNum aliceNodeNum = MeshNodeId::nodeNumFromPublicKey(alicePublicKey, sizeof(alicePublicKey));

    // Bob
    uint8_t bobPrivateKey[32], bobPublicKey[32];
    bool keypair_gen_ok_bob = MeshCryptoPKI::generateKeyPair(bobPublicKey, bobPrivateKey);
    if (!keypair_gen_ok_bob) {
        printf("Failed to generate keypair for Bob\n");
        assert(false && "");
    }
    MeshCryptoPKI pki_bob;
    pki_bob.setPrivateKey(bobPrivateKey);
    NodeNum bobNodeNum = MeshNodeId::nodeNumFromPublicKey(bobPublicKey, sizeof(bobPublicKey));

    printf("===================== BEGIN SIGNING (Ed25519) =====================\n");
    // Signing
    const char secret_message[] = "This is a secret message";
    uint8_t signature[64];
    bool sign_ok = pki_alice.signPayload(aliceNodeNum, 12345, 1, (const uint8_t *)secret_message,
                                         sizeof(secret_message), signature);
    if (!sign_ok) {
        printf("Failed to sign the message\n");
        assert(false && "");
    }
    printf("Signature: \n");
    printHex(signature, sizeof(signature));

    printf("positive test: verification\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    if (MeshCryptoPKI::verifyPayload(alicePublicKey, aliceNodeNum, 12345, 1,
                                     (const uint8_t *)secret_message, sizeof(secret_message),
                                     signature)) {
        printf("valid\n");
    }
    else {
        printf("invalid\n");
        assert(false && "invalid");
    }
    printf("\n");

    printf("negative test: verification with wrong message\n");
    printf("Expected: invalid\n");
    printf("Result:   ");
    char wrong_message[] = "This is a wrong message\0";
    if (MeshCryptoPKI::verifyPayload(alicePublicKey, aliceNodeNum, 12345, 1,
                                     (const uint8_t *)wrong_message, sizeof(wrong_message),
                                     signature)) {
        printf("valid\n");
        assert(false && "");
    }
    else {
        printf("invalid\n");
    }
    printf("\n");

    printf("negative test: verification with wrong signature\n");
    printf("Expected: invalid\n");
    printf("Result:   ");
    uint8_t wrong_signature[64];
    fillRandom(wrong_signature, sizeof(wrong_signature));
    if (MeshCryptoPKI::verifyPayload(alicePublicKey, aliceNodeNum, 12345, 1,
                                     (const uint8_t *)secret_message, sizeof(secret_message),
                                     wrong_signature)) {
        printf("valid\n");
        assert(false && "");
    }
    else {
        printf("invalid\n");
    }
    printf("\n");

    printf("===================== END SIGNING (Ed25519) =====================\n\n");
    printf("===================== BEGIN PKI ENCRYPTION =====================\n\n");

    // check the public key regeneration
    printf("positive test: public key regeneration\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    uint8_t aliceRecreatedPublicKey[32];
    bool regeneration_ok = MeshCryptoPKI::regeneratePublicKey(aliceRecreatedPublicKey,
                                                              alicePrivateKey);
    if (!regeneration_ok) {
        assert(false && "failed to regenerate public key");
    }

    if (memcmp(alicePublicKey, aliceRecreatedPublicKey, 32) == 0) {
        printf("valid\n");
    }
    else {
        printf("invalid\n");
        assert(false && "");
    }
    printf("\n");

    // they exchange public keys and compute the shared secret
    size_t encrypted_msg_len = sizeof(secret_message)+12;
    uint8_t *encrypted_msg = new uint8_t[encrypted_msg_len];

    bool encrypt_res = pki_alice.encrypt(bobNodeNum, aliceNodeNum, bobPublicKey, 12345,
                                         (const uint8_t *)secret_message, sizeof(secret_message),
                                         encrypted_msg);

    if (!encrypt_res) {
        assert(false && "failed to encrypt message");
    }
    printf("test: encrypted data should not equal to the original data:\n");

    {
        size_t helper_buffer_len = encrypted_msg_len + 1;
        uint8_t *helper_buffer = new uint8_t[helper_buffer_len];
        memset(helper_buffer, 0, helper_buffer_len);
        memcpy(helper_buffer, encrypted_msg, encrypted_msg_len);
        helper_buffer[helper_buffer_len - 1] = '\0';
        printf("encrypted message: %s\n", helper_buffer);
        delete[] helper_buffer;
    }
    printf("expected: not equal\n");
    printf("result:   ");
    if (memcmp(encrypted_msg, secret_message, sizeof(secret_message)) != 0) {
        printf("not equal\n");
    }
    else {
        printf("equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("test: data should equal to the original data after decryption\n");
    size_t decrypted_msg_len = sizeof(secret_message);
    char *decrypted_msg = new char[decrypted_msg_len];
    bool decrypt_res = pki_bob.decrypt(aliceNodeNum, alicePublicKey, 12345, encrypted_msg,
                                       encrypted_msg_len, (uint8_t *)decrypted_msg);
    {
        size_t helper_buffer_len = decrypted_msg_len + 1;
        uint8_t *helper_buffer = new uint8_t[helper_buffer_len];
        memset(helper_buffer, 0, helper_buffer_len);
        memcpy(helper_buffer, decrypted_msg, decrypted_msg_len);
        helper_buffer[helper_buffer_len - 1] = '\0';
        printf("decrypted message: %s\n", helper_buffer);
        delete[] helper_buffer;
    }
    if (!decrypt_res) {
        printf("failed to decrypt message\n");
        assert(false && "");
    }

    printf("expected: equal\n");
    printf("result:   ");
    if (memcmp(decrypted_msg, secret_message, sizeof(secret_message)) == 0) {
        printf("equal\n");
    }
    else {
        printf("not equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("===================== END PKI ENCRYPTION =====================\n\n");

    delete[] encrypted_msg;
    delete[] decrypted_msg;
    uint32_t end = ztimer_now(ZTIMER_MSEC);
    printf("Time taken: %ld ms\n", (long int)end - start);
    return 0;
}
