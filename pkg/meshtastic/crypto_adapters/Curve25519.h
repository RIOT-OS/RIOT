#pragma once

#include <cstring>

#include "RNG.h"
#include "monocypher.h"

class Curve25519 {
public:
    /**
     * @brief Evaluates the Curve25519 function.
     * if x is 0, regenerate the public key from the private key

     * @param result output public key
     * @param s input private key
     * @param x input value of something
     * @return true
     * @return false
     */
    static bool eval(uint8_t result[32], const uint8_t s[32], const uint8_t x[32])
    {
        memset(result, 0, 32);
        if (!x) {
            crypto_x25519_public_key(result, s);
        }
        else {
            crypto_x25519(result, s, x);
        }

        if(!result){
            return false;
        }
        return true;
    }

    /**
     * Generates a keypair
     * @param k public key
     * @param f private key
     */
    static void dh1(uint8_t k[32], uint8_t f[32])
    {
        CryptRNG.rand(f, 32);
        f[0] &= 0xF8;
        f[31] = (f[31] & 0x7F) | 0x40;
        crypto_x25519_public_key(k, f);
    }

    /**
     * @brief derives the shared key
     *
     * @param k input: remote public key, output becomes shared secret key
     * @param f local private key
     * @return true
     * @return false
     */
    static bool dh2(uint8_t k[32], uint8_t f[32])
    {
        uint8_t shared_secret[32];
        crypto_x25519(shared_secret, f, k);
        memcpy(k, shared_secret, 32);
        return true;
    }

    static bool isWeakPoint(const uint8_t point[32])
    {
        /**
         * Assume the keys never weak
         * TODO: implement this function to check for weak points
         */
        return false;
    }

    // Constructor and destructor are private - cannot instantiate this class.
    Curve25519()
    {
    }
    ~Curve25519()
    {
    }
};
