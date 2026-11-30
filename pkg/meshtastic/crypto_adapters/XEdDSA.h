#include "Ed25519.h"
#include "monocypher-ed25519.h"
#include "monocypher.h"

#include <cstring>
#include <cstdio>

// imported from https://monocypher.org/manual/eddsa
class XEdDSA : public Ed25519 {
public:

    static void curveToEdPublic(const uint8_t curvePub[32], uint8_t edPub[32]){
        crypto_x25519_to_eddsa(edPub, curvePub);
    }
    /**
     * @brief generated ed25519 keypairs from curve25519 private key
     *
     * @param curve_privkey
     * @param ed_privkey
     * @param ed_pubkey
     */
    static void priv_curve_to_ed_keys(uint8_t *curve_privkey, uint8_t *xeddsa_privkey,
                                      uint8_t *xeddsa_pubkey)
    {
        const uint8_t zero[32] = { 0 };
        const uint8_t minus_1[32] = {
            0xec, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7,
            0xa2, 0xde, 0xf9, 0xde, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10,
        };
        /* Key pairs */
        crypto_eddsa_trim_scalar(xeddsa_privkey, curve_privkey);
        crypto_eddsa_scalarbase(xeddsa_pubkey, xeddsa_privkey);
        int is_negative = xeddsa_pubkey[31] & 0x80; /* Retrieve sign bit */
        xeddsa_pubkey[31] &= 0x7f;                  /* Clear sign bit    */
        if (is_negative) {
            /* a = -a */
            crypto_eddsa_mul_add(xeddsa_privkey, xeddsa_privkey, minus_1, zero);
        }
    }
    // baseMul, if given, computes R = r * B; the signature is byte-identical either way.
    static void sign(uint8_t signature[64], const uint8_t secret_key[32],
                     const uint8_t publicKey[32], const void *message, size_t message_size)

    {
        (void) publicKey; //public key is unused
        uint8_t random[64];
        memcpy(random, signature, 64);
        memset(signature, 0, 64); // is this necessary ?

        /* Key pairs */
        uint8_t xeddsa_pubkey[32];  /* XEdDSA public key  */
        uint8_t xeddsa_privkey[32]; /* XEdDSA private key */

        priv_curve_to_ed_keys((uint8_t *)secret_key, xeddsa_privkey, xeddsa_pubkey);

        const uint8_t prefix[32] = {
            0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
            0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
            0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        };

        /* Secret nonce r */
        uint8_t r[64];
        crypto_sha512_ctx ctx;
        crypto_sha512_init(&ctx);
        crypto_sha512_update(&ctx, prefix, 32);
        crypto_sha512_update(&ctx, xeddsa_privkey, 32);
        crypto_sha512_update(&ctx, (const uint8_t *) message, message_size);
        crypto_sha512_update(&ctx, random, 64);
        crypto_sha512_final(&ctx, r);
        crypto_eddsa_reduce(r, r);

        /* First half of the signature R */
        uint8_t R[32];
        crypto_eddsa_scalarbase(R, r);

        /* hash(R || A || M) */
        uint8_t H[64];
        crypto_sha512_init(&ctx);
        crypto_sha512_update(&ctx, R, 32);
        crypto_sha512_update(&ctx, xeddsa_pubkey, 32);
        crypto_sha512_update(&ctx, (const uint8_t *) message, message_size);
        crypto_sha512_final(&ctx, H);
        crypto_eddsa_reduce(H, H);

        /* Signature */
        memcpy(signature, R, 32);
        crypto_eddsa_mul_add(signature + 32, xeddsa_privkey, H, r);

        /* Wipe secrets (A, R, and H are not secret) */
        crypto_wipe(xeddsa_privkey, 32);
        crypto_wipe(r, 32);
    }

    static bool verify(const uint8_t signature[64], const uint8_t public_key[32],
                       const void *message, size_t message_size)
    {
        /* Convert X25519 key to EdDSA */
        uint8_t A[32];
        crypto_x25519_to_eddsa(A, public_key);

        /* hash(R || A || M) */
        uint8_t H[64];
        crypto_sha512_ctx ctx;
        crypto_sha512_init(&ctx);
        crypto_sha512_update(&ctx, signature, 32);
        crypto_sha512_update(&ctx, A, 32);
        crypto_sha512_update(&ctx, (const uint8_t *) message, message_size);
        crypto_sha512_final(&ctx, H);
        crypto_eddsa_reduce(H, H);

        int result = crypto_eddsa_check_equation(signature, A, H);
        printf("XEdDSA::verify= %d\n", result);
        /* Check signature */
        return 0;
    }

private:
    XEdDSA() = delete;
    ~XEdDSA() = delete;
};
