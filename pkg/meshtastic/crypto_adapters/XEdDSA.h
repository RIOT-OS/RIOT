#pragma once
#include "Ed25519.h"

class XEdDSA : public Ed25519 {
public:
    static void curveToEdPublic(const uint8_t curve_pubkey[32], uint8_t ed_pubkey[32]);
    
    
    /**
     * @brief generated ed25519 keypairs from curve25519 private key
     *
     * @param curve_privkey
     * @param ed_privkey
     * @param ed_pubkey
     */
    static void priv_curve_to_ed_keys(uint8_t *curve_privkey, uint8_t *ed_privkey,
                                      uint8_t *ed_pubkey);
    
    static void sign(uint8_t signature[64], const uint8_t ed_privkey[32],
                     const uint8_t ed_pubkey[32], const void *message, size_t message_size);

    static bool verify(const uint8_t signature[64], const uint8_t eddsa_pubkey[32],
                       const void *message, size_t message_size);

private:
    XEdDSA() = delete;
    ~XEdDSA() = delete;
};
