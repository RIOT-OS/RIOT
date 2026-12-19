#pragma once

#include <cstdint>
#include <cstring>

class Ed25519 {
public:
    static void sign(uint8_t signature[64], const uint8_t ed_privkey[32],
                     const uint8_t ed_pubkey[32], const void *message, size_t len);
    static bool verify(const uint8_t signature[64], const uint8_t ed_pubkey[32],
                       const void *message, size_t len);

    static void generatePrivateKey(uint8_t ed_privkey[32]);
    static void derivePublicKey(uint8_t ed_pubkey[32], const uint8_t ed_privkey[32]);

protected:
    // Constructor and destructor are private - cannot instantiate this class.
    Ed25519() = delete;
    ~Ed25519() = delete;
};
