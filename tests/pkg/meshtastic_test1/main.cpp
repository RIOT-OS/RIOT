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

void sha256Hash(uint8_t *data, size_t len)
{
    SHA256 hash;
    hash.reset();

    const size_t chunkSize = 16;
    size_t pos = 0;
    while (pos < len) {
        size_t remaining = len - pos;
        size_t toProcess = (remaining > chunkSize) ? chunkSize : remaining;
        hash.update(data + pos, toProcess);
        pos += toProcess;
    }

    hash.finalize(data, 32);
}

static void curveToEdPublic(const uint8_t curvePub[32], uint8_t edPub[32])
{
    crypto_x25519_to_eddsa(edPub, curvePub);
}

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

    printf("===================== BEGIN SIGNING (Ed25519) =====================\n");
    // Signing
    const char secret_message[] = "This is a secret message";
    uint8_t signPrivateKey[32], signPublicKey[32], signature[64];
    Ed25519::generatePrivateKey(signPrivateKey);
    Ed25519::derivePublicKey(signPublicKey, signPrivateKey);

    Ed25519::sign(signature, signPrivateKey, signPublicKey, secret_message, sizeof(secret_message));
    printf("Signature: \n");
    printHex(signature, sizeof(signature));

    printf("positive test: verification\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    if (Ed25519::verify(signature, signPublicKey, secret_message, sizeof(secret_message))) {
        printf("valid\n");
    }
    else {
        printf("invalid\n");
        assert(false && "");
    }
    printf("\n");

    printf("negative test: verification with wrong message\n");
    printf("Expected: invalid\n");
    printf("Result:   ");
    char wrong_message[] = "This is a wrong message\0";
    if (Ed25519::verify(signature, signPublicKey, wrong_message, sizeof(wrong_message))) {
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
    libmeshtastic_leaf::fillRandom(wrong_signature, sizeof(wrong_signature));
    if (Ed25519::verify(wrong_signature, signPublicKey, secret_message, sizeof(secret_message))) {
        printf("valid\n");
        assert(false && "");
    }
    else {
        printf("invalid\n");
    }
    printf("\n");

    printf("===================== END SIGNING (Ed25519) =====================\n\n");
    printf("===================== BEGIN KEY EXCHANGE (X25519) =====================\n\n");
    uint8_t alicePrivateKey[32], alicePublicKey[32];
    uint8_t bobPrivateKey[32], bobPublicKey[32];
    // Alice generates her key pair
    Curve25519::dh1(alicePublicKey, alicePrivateKey);
    // Bob generates his key pair
    Curve25519::dh1(bobPublicKey, bobPrivateKey);

    // check the public key regeneration
    printf("positive test: public key regeneration\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    uint8_t aliceRecreatedPublicKey[32];
    Curve25519::eval(aliceRecreatedPublicKey, alicePrivateKey, nullptr);
    if (memcmp(alicePublicKey, aliceRecreatedPublicKey, 32) == 0) {
        printf("valid\n");
    }
    else {
        printf("invalid\n");
        assert(false && "");
    }
    printf("\n");

    // they exchange public keys and compute the shared secret
    uint8_t aliceSharedSecret[32], bobSharedSecret[32];
    {
        // alice computes
        uint8_t save_public_key[32];
        memcpy(save_public_key, bobPublicKey, 32);
        Curve25519::dh2(bobPublicKey, alicePrivateKey);
        memcpy(aliceSharedSecret, bobPublicKey, 32);
        memcpy(bobPublicKey, save_public_key, 32);
    }

    {
        // bob computes
        uint8_t save_public_key[32];
        memcpy(save_public_key, alicePublicKey, 32);
        Curve25519::dh2(alicePublicKey, bobPrivateKey);
        memcpy(bobSharedSecret, alicePublicKey, 32);
        memcpy(alicePublicKey, save_public_key, 32);
    }
    printf("positive test: shared secret computation\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    if (memcmp(aliceSharedSecret, bobSharedSecret, 32) == 0) {
        printf("valid\n");
    }
    else {
        assert(false && "Shared secrets do not match");
        printf("invalid\n");
    }
    printf("\n");
    printf("Test: comparison of the hashed shared secrets\n");
    uint8_t aliceSharedSecretHash[32], bobSharedSecretHash[32];
    memcpy(aliceSharedSecretHash, aliceSharedSecret, 32);
    memcpy(bobSharedSecretHash, bobSharedSecret, 32);
    sha256Hash(aliceSharedSecretHash, 32);
    sha256Hash(bobSharedSecretHash, 32);
    printf("expected: same hash\n");
    printf("result:   ");
    if (memcmp(aliceSharedSecretHash, bobSharedSecretHash, 32) == 0) {
        printf("same hash\n");
    }
    else {
        assert(false && "Shared secret hashes do not match");
        printf("different hash\n");
    }
    printf("\n");
    printf("===================== END KEY EXCHANGE (X25519) =====================\n\n");
    printf("===================== BEGIN KEY EXCHANGE + SIGNING (XEdDSA) =====================\n\n");
    uint8_t curve_privatekey[32], curve_publickey[32];
    uint8_t xeddsa_privatekey[32], xeddsa_publickey[32];
    Curve25519::dh1(curve_publickey, curve_privatekey);
    uint8_t curve_privatekey_verify[32];
    memcpy(curve_privatekey_verify, curve_privatekey, sizeof(curve_privatekey));
    XEdDSA::priv_curve_to_ed_keys(curve_privatekey, xeddsa_privatekey, xeddsa_publickey);
    printf("XEdDSA action is performed!\n");
    printf("Curve Private Key changed? \n");
    printf("Expected: no\n");
    printf("Result:   ");
    if (memcmp(curve_privatekey, curve_privatekey_verify, sizeof(curve_privatekey)) == 0) {
        printf("no");
    }
    else {
        printf("yes");
        assert(false && "Curve private key changed");
    }
    printf("\n");
    printf("XEdDSA Sign Private Key: \n");
    printHex(xeddsa_privatekey, sizeof(xeddsa_privatekey));
    printf("XEdDSA Sign Public Key: \n");
    printHex(xeddsa_publickey, sizeof(xeddsa_publickey));
    uint8_t xeddsa_signature[64];
    memset(xeddsa_signature, 0, sizeof(xeddsa_signature));
    libmeshtastic_leaf::fillRandom(xeddsa_signature, 32);
    XEdDSA::sign(xeddsa_signature, xeddsa_privatekey, xeddsa_publickey, secret_message,
                 sizeof(secret_message));

    printf("positive test: verification\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    if (XEdDSA::verify(xeddsa_signature, xeddsa_publickey, secret_message,
                       sizeof(secret_message))) {
        printf("valid\n");
    }
    else {
        assert(false && "Signature verification failed");
        printf("invalid\n");
    }
    printf("\n");
    printf("negative test: verification with wrong message\n");
    printf("Expected: invalid\n");
    printf("Result:   ");
    if (XEdDSA::verify(xeddsa_signature, xeddsa_publickey, wrong_message, sizeof(wrong_message))) {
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
    libmeshtastic_leaf::fillRandom(wrong_signature, sizeof(wrong_signature));
    if (XEdDSA::verify(wrong_signature, xeddsa_publickey, secret_message, sizeof(secret_message))) {
        printf("valid\n");
        assert(false && "");
    }
    else {
        printf("invalid\n");
    }
    printf("\n");
    printf("negative test: verification with wrong public key\n");
    printf("Expected: invalid\n");
    printf("Result:   ");
    uint8_t wrong_pubkey[32];
    libmeshtastic_leaf::fillRandom(wrong_pubkey, sizeof(wrong_pubkey));
    if (XEdDSA::verify(xeddsa_signature, wrong_pubkey, secret_message, sizeof(secret_message))) {
        printf("valid\n");
        assert(false && "");
    }
    else {
        printf("invalid\n");
    }
    printf("\n");

    printf("positive test: convert curve_pubkey to ed_pubkey and compare\n");
    printf("Expected: valid\n");
    printf("Result:   ");
    uint8_t generated_ed_pubkey[32];
    curveToEdPublic(curve_publickey, generated_ed_pubkey);
    if (memcmp(generated_ed_pubkey, xeddsa_publickey, sizeof(generated_ed_pubkey)) == 0) {
        printf("valid\n");
    }
    else {
        printf("invalid\n");
        assert(false && "");
    }
    printf("\n");

    printf("===================== END KEY EXCHANGE + SIGNING (XEdDSA) =====================\n\n");

    printf("===================== BEGIN ENCRYPTION BLOCK (AES 128) =====================\n\n");
    char *data_encryption_128 = new char[sizeof(secret_message)];
    char *data_decryption_128 = new char[sizeof(secret_message)];
    libmeshtastic_leaf::CryptoKey key_128;
    key_128.length = 16;
    libmeshtastic_leaf::fillRandom(key_128.bytes, key_128.length);

    BlockCipher *aes128_alice = new AES128();

    memset(data_encryption_128, 0, sizeof(secret_message));
    aes128_alice->setKey(key_128.bytes, 16);
    aes128_alice->encryptBlock((uint8_t *)data_encryption_128, (const uint8_t *)secret_message);
    printf("test: data should not equal to the original data\n");
    printf("expected: not equal\n");
    printf("result:   ");
    if (memcmp(data_encryption_128, secret_message, 16) != 0) {
        printf("not equal\n");
    }
    else {
        printf("equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("test: data should equal to the original data after decryption\n");
    BlockCipher *aes128_bob = new AES128();
    aes128_bob->setKey(key_128.bytes, 16);
    memset(data_decryption_128, 0, sizeof(secret_message));
    aes128_bob->decryptBlock((uint8_t *)data_decryption_128, (const uint8_t *)data_encryption_128);
    printf("expected: equal\n");
    printf("result:   ");
    if (memcmp(data_decryption_128, secret_message, 16) == 0) {
        printf("equal\n");
    }
    else {
        printf("not equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("===================== END ENCRYPTION BLOCK (AES 128) =====================\n\n");

    printf(
        "===================== BEGIN ENCRYPTION (MeshCrypto - AES128) =====================\n\n");

    memset(data_encryption_128, 0, sizeof(secret_message));

    libmeshtastic_leaf::MeshCrypto crypto128_alice;
    crypto128_alice.setKey(key_128);
    memcpy(data_encryption_128, secret_message, sizeof(secret_message));
    printf("Data before 128-bit encryption: >%s<\n", data_encryption_128);

    crypto128_alice.encrypt(1234, 42, (uint8_t *)data_encryption_128, sizeof(data_encryption_128));
    printf("test: data should not equal to the original data\n");
    printf("expected: not equal\n");
    printf("result:   ");
    if (memcmp(data_encryption_128, secret_message, sizeof(secret_message)) != 0) {
        printf("not equal\n");
    }
    else {
        printf("equal\n");
        assert(false && "");
    }
    printf("\n");

    libmeshtastic_leaf::MeshCrypto crypto128_bob;
    crypto128_bob.setKey(key_128);
    printf("test: data should equal to the original data after decryption\n");
    crypto128_bob.decrypt(1234, 42, (uint8_t *)data_encryption_128, sizeof(data_encryption_128));
    printf("Data after decryption: >%s<\n", data_encryption_128);
    printf("expected: equal\n");
    printf("result:   ");
    if (memcmp(data_encryption_128, secret_message, sizeof(secret_message)) == 0) {
        printf("equal\n");
    }
    else {
        printf("not equal\n");
        assert(false && "");
    }
    printf("\n");
    delete[] data_encryption_128;
    delete[] data_decryption_128;
    printf("===================== END ENCRYPTION (MeshCrypto - AES128) =====================\n\n");

    printf("===================== BEGIN ENCRYPTION BLOCK (AES 256) =====================\n\n");
    char *data_encryption_256 = new char[sizeof(secret_message)];
    char *data_decryption_256 = new char[sizeof(secret_message)];
    libmeshtastic_leaf::CryptoKey key_256;
    key_256.length = 32;
    libmeshtastic_leaf::fillRandom(key_256.bytes, key_256.length);

    BlockCipher *aes256_alice = new AES256();

    memset(data_encryption_256, 0, sizeof(secret_message));
    aes256_alice->setKey(key_256.bytes, 32);
    aes256_alice->encryptBlock((uint8_t *)data_encryption_256, (const uint8_t *)secret_message);
    printf("test: data should not equal to the original data\n");
    printf("expected: not equal\n");
    printf("result:   ");
    if (memcmp(data_encryption_256, secret_message, 16) != 0) {
        printf("not equal\n");
    }
    else {
        printf("equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("test: data should equal to the original data after decryption\n");
    BlockCipher *aes256_bob = new AES256();
    aes256_bob->setKey(key_256.bytes, 32);
    memset(data_decryption_256, 0, sizeof(secret_message));
    aes256_bob->decryptBlock((uint8_t *)data_decryption_256, (const uint8_t *)data_encryption_256);
    printf("expected: equal\n");
    printf("result:   ");
    if (memcmp(data_decryption_256, secret_message, 16) == 0) {
        printf("equal\n");
    }
    else {
        printf("not equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("===================== END ENCRYPTION BLOCK (AES 256) =====================\n\n");

    printf(
        "===================== BEGIN ENCRYPTION (MeshCrypto - AES256) =====================\n\n");
    memset(data_encryption_256, 0, sizeof(secret_message));
    libmeshtastic_leaf::MeshCrypto crypto256_alice;
    crypto256_alice.setKey(key_256);
    memcpy(data_encryption_256, secret_message, sizeof(secret_message));
    printf("Data before 256-bit encryption: >%s<\n", data_encryption_256);

    crypto256_alice.encrypt(1234, 42, (uint8_t *)data_encryption_256, sizeof(data_encryption_256));
    printf("test: data should not equal to the original data\n");
    printf("expected: not equal\n");
    printf("result:   ");
    if (memcmp(data_encryption_256, secret_message, sizeof(secret_message)) != 0) {
        printf("not equal\n");
    }
    else {
        printf("equal\n");
        assert(false && "");
    }
    printf("\n");

    printf("test: data should equal to the original data after decryption\n");
    libmeshtastic_leaf::MeshCrypto crypto256_bob;
    crypto256_bob.setKey(key_256);
    crypto256_bob.decrypt(1234, 42, (uint8_t *)data_encryption_256, sizeof(data_encryption_256));
    printf("Data after decryption: >%s<\n", data_encryption_256);
    printf("expected: equal\n");
    printf("result:   ");
    if (memcmp(data_encryption_256, secret_message, sizeof(secret_message)) == 0) {
        printf("equal\n");
    }
    else {
        printf("not equal\n");
        assert(false && "");
    }
    printf("\n");
    delete[] data_encryption_256;
    delete[] data_decryption_256;
    printf("===================== END ENCRYPTION (MeshCrypto - AES256) =====================\n\n");

    printf("===================== BEGIN AES-CCM =====================\n\n");

    uint8_t nonce[13];
    libmeshtastic_leaf::fillRandom(nonce, 13);
    const uint8_t aad[8] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 };

    const uint8_t expectedCrypt[8] = { 0x58, 0x8C, 0x97, 0x9A, 0x61, 0xC6, 0x63, 0xD2 };
    const uint8_t expectedTag[8] = { 0x17, 0xE8, 0xD1, 0x2C, 0xFD, 0xF9, 0x26, 0xE0 };

    size_t crypt_size = sizeof(secret_message) + sizeof(expectedTag);
    uint8_t *crypt = new uint8_t[crypt_size];
    uint8_t *tag = new uint8_t[sizeof(expectedTag)];
    uint8_t *recovered = new uint8_t[sizeof(secret_message)];
    uint8_t aes_ccm_key[32];
    libmeshtastic_leaf::fillRandom((uint8_t *)aes_ccm_key, 32);
    uint8_t *auth = crypt + sizeof(secret_message);

    printf("test: data should not equal to the original data\n");
    bool ccm_ae_result = libmeshtastic_leaf::aes_ccm_ae(aes_ccm_key, 32, nonce, 8,
                                                        (const uint8_t *)secret_message,
                                                        sizeof(secret_message), nullptr, 0, crypt,
                                                        auth);
    printf("result after aes_ccm_ae: %d\n", ccm_ae_result);
    printf("data after AES-CCM encryption: \n");
    {
        char *to_print = new char[sizeof(secret_message)];
        memcpy(to_print, crypt, sizeof(secret_message));
        printf("%s\n", to_print);
        delete[] to_print;
    }

    printf("\nexpected: not equal\n");
    printf("result:   ");
    if (memcmp(crypt, secret_message, sizeof(secret_message)) != 0) {
        printf("not equal\n");
    }
    else {
        printf("equal\n");
        assert(false && "");
    }
    printf("\n");
    printf("test: data should equal to the original data after decryption\n");
    bool ccm_ad_result = libmeshtastic_leaf::aes_ccm_ad(aes_ccm_key, 32, nonce, 8, crypt,
                                                        crypt_size, nullptr, 0, auth, recovered);
    printf("result after aes_ccm_ad: %d\n", ccm_ad_result);
    printf("data after AES-CCM decryption: \n");
    printf("%s\n", recovered);
    printf("expected: equal\n");
    printf("result:   ");
    if (memcmp(recovered, secret_message, sizeof(secret_message)) == 0) {
        printf("equal\n");
    }
    else {
        printf("not equal\n");
        assert(false && "");
    }
    printf("\n");
    delete[] recovered;
    delete[] tag;
    delete[] crypt;
    printf("===================== END AES-CCM =====================\n\n");

    uint32_t end = ztimer_now(ZTIMER_MSEC);
    printf("Time taken: %ld ms\n", (long int)end - start);
    return 0;
}
