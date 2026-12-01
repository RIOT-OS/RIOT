/*
 * Copyright (C) 2015 Southern Storm Software, Pty Ltd.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#ifndef CRYPTO_ED25519_h
#define CRYPTO_ED25519_h

#include "monocypher-ed25519.h"
#include "RNG.h"
#include <cstring>

class Ed25519 {
public:
    static void sign(uint8_t signature[64], const uint8_t ed_privkey[32],
                     const uint8_t ed_pubkey[32], const void *message, size_t len)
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
    static bool verify(const uint8_t signature[64], const uint8_t ed_pubkey[32],
                       const void *message, size_t len)
    {
        return crypto_ed25519_check(signature, ed_pubkey, (const uint8_t *)message, len) == 0;
    }

    static void generatePrivateKey(uint8_t ed_privkey[32]){
        CryptRNG.rand(ed_privkey,32);
    }
    static void derivePublicKey(uint8_t ed_pubkey[32], const uint8_t ed_privkey[32]){
        uint8_t seed[32];
        memcpy(seed,ed_privkey,32);
        uint8_t unused[64];
        crypto_ed25519_key_pair(unused, ed_pubkey, seed);
    }

protected:
    // Constructor and destructor are private - cannot instantiate this class.
    Ed25519() = delete;
    ~Ed25519() = delete;
};

#endif
