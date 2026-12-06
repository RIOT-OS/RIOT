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

#ifndef CRYPTO_CURVE25519_h
#define CRYPTO_CURVE25519_h

#include "monocypher.h"
#include "RNG.h"
#include <cstring>

class Curve25519
{
public:
    /**
     * @brief Evaluates the Curve25519 function.
     * if x is nullptr, regenerate the public key from the private key

     * @param result public key
     * @param s private key
     * @param x input value
     * @return true 
    * @return false 
    */
    static bool eval(uint8_t result[32], const uint8_t s[32], const uint8_t x[32]){
        if(x == nullptr){
            crypto_x25519_public_key(result, s);
            return true;
        }
        return false;        
    }

    /**
     * Generates a keypair
     * @param k public key
     * @param f private key
     */
    static void dh1(uint8_t k[32], uint8_t f[32]){
        CryptRNG.rand(f, 32);
        crypto_x25519_public_key(k,f);
    }

    /**
     * @brief derives the shared key 
     * 
     * @param k input: remote public key, output becomes shared secret key
     * @param f local private key
     * @return true 
     * @return false 
     */
    static bool dh2(uint8_t k[32], uint8_t f[32]){
        uint8_t shared_secret[32];
        crypto_x25519(shared_secret, f, k);
        memcpy(k, shared_secret, 32);
        return true;
    }

    static bool isWeakPoint(const uint8_t point[32]){
        /**
         * Assume the keys never weak
         * TODO: implement this function to check for weak points
         */
        return false; 
    }

    // Constructor and destructor are private - cannot instantiate this class.
    Curve25519() {}
    ~Curve25519() {}
};

#endif
