// #include <Arduino.h>
#include "Ed25519.h"
#include "monocypher.h"
#include "monocypher-ed25519.h"

// imported from SUPERCOP by Daniel J. Bernstein which is public domain

// typedef uint64_t crypto_uint64;
// typedef int64_t crypto_int64;

// typedef int32_t crypto_int32;

// typedef crypto_int32 fe[10];

// static crypto_uint64 load_3(const unsigned char *in);

// static crypto_uint64 load_4(const unsigned char *in);

// void fe_sub(fe h, fe f, fe g);

// void fe_frombytes(fe h, const unsigned char *s);

// void fe_1(fe h);

// void fe_add(fe h, const fe f, const fe g);

// void fe_sq(fe h, const fe f);

// void fe_mul(fe h, const fe f, const fe g);

// void fe_invert(fe out, const fe z);

// void fe_tobytes(unsigned char *s, const fe h);

// // Computes the encoded point scalar * B (B = Ed25519 base point), for example on a
// // crypto accelerator. scalar is 32 bytes little-endian, already reduced mod q.
// // Returns false to make sign() fall back to its own software multiplication.
// typedef bool (*XEdDSABaseMulFn)(void *ctx, uint8_t point[32], const uint8_t scalar[32]);

class XEdDSA : public Ed25519 {
public:
    /**
     * @brief generated ed25519 keypairs from curve25519 private key
     *
     * @param curve_privkey
     * @param ed_privkey
     * @param ed_pubkey
     */
    static void priv_curve_to_ed_keys(uint8_t *curve_privkey, uint8_t *ed_privkey,
                                      uint8_t *ed_pubkey)
    {
        // crypto_x25519_to_eddsa(ed_pubkey, curve_privkey);
    }
    // baseMul, if given, computes R = r * B; the signature is byte-identical either way.
    static void sign(uint8_t signature[64], const uint8_t secret_key[32],
                     const uint8_t publicKey[32], const void *message, size_t message_size,
                     XEdDSABaseMulFn baseMul = nullptr, void *baseMulCtx = nullptr)

    {
        uint8_t random[64];
        static const uint8_t zero[32] = { 0 };
        static const uint8_t minus_1[32] = {
            0xec, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7,
            0xa2, 0xde, 0xf9, 0xde, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10,
        };
        static const uint8_t prefix[32] = {
            0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
            0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
            0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        };

        /* Key pair (a, A) */
        uint8_t A[32]; /* XEdDSA public key  */
        uint8_t a[32]; /* XEdDSA private key */
        crypto_eddsa_trim_scalar(a, secret_key);
        crypto_eddsa_scalarbase(A, a);
        int is_negative = A[31] & 0x80; /* Retrieve sign bit */
        A[31] &= 0x7f;                  /* Clear sign bit    */
        if (is_negative) {
            /* a = -a */
            crypto_eddsa_mul_add(a, a, minus_1, zero);
        }

        /* Secret nonce r */
        uint8_t r[64];
        crypto_sha512_ctx ctx;
        crypto_sha512_init(&ctx);
        crypto_sha512_update(&ctx, prefix, 32);
        crypto_sha512_update(&ctx, a, 32);
        crypto_sha512_update(&ctx, message, message_size);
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
        crypto_sha512_update(&ctx, A, 32);
        crypto_sha512_update(&ctx, message, message_size);
        crypto_sha512_final(&ctx, H);
        crypto_eddsa_reduce(H, H);

        /* Signature */
        memcpy(signature, R, 32);
        crypto_eddsa_mul_add(signature + 32, a, H, r);

        /* Wipe secrets (A, R, and H are not secret) */
        crypto_wipe(a, 32);
        crypto_wipe(r, 32);
    }

private:
    static void deriveKeys(SHA512 *hash, limb_t *a, const uint8_t privateKey[32]);
};
