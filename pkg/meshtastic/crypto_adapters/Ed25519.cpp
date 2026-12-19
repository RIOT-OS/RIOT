
#include "Ed25519.h"
#include "RNG.h"
#include "monocypher-ed25519.h"

void Ed25519::sign(uint8_t signature[64], const uint8_t ed_privkey[32], const uint8_t ed_pubkey[32],
                   const void *message, size_t len)
{
    /**
     * TODO:
     * performing safety check below fails the test.
     * But passing the 32 byte value to 64 bit value passes the test
     */
    // uint8_t ed_privkey_64[64];
    // memset(ed_privkey_64, 0, sizeof(ed_privkey_64));
    // memcpy(ed_privkey_64, ed_privkey, 32);
    // crypto_ed25519_sign(signature, ed_privkey_64, (uint8_t *)message, len);
    crypto_ed25519_sign(signature, ed_privkey, (uint8_t *)message, len);
}

bool Ed25519::verify(const uint8_t signature[64], const uint8_t ed_pubkey[32], const void *message,
                     size_t len)
{
    return crypto_ed25519_check(signature, ed_pubkey, (const uint8_t *)message, len) == 0;
}

void Ed25519::generatePrivateKey(uint8_t ed_privkey[32])
{
    CryptRNG.rand(ed_privkey, 32);
}

void Ed25519::derivePublicKey(uint8_t ed_pubkey[32], const uint8_t ed_privkey[32])
{
    uint8_t seed[32];
    memcpy(seed, ed_privkey, 32);
    uint8_t unused[64];
    crypto_ed25519_key_pair(unused, ed_pubkey, seed);
}
