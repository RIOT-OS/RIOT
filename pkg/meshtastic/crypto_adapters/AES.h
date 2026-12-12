#pragma once

// C++ Libraries
#include <cstddef>
#include <cstdint>

#include "BlockCipher.h"
#include "crypto/ciphers.h"

class AESCommon : public BlockCipher {
public:
    virtual ~AESCommon();

    size_t blockSize() const override;

    void encryptBlock(uint8_t *output, const uint8_t *input) override;
    void decryptBlock(uint8_t *output, const uint8_t *input) override;

    void clear() override;

protected:
    AESCommon();

    cipher_t _cipher;
    size_t _key_size = 0;
    bool _initialized = false;
};

class AES128 : public AESCommon {
public:
    AES128();
    virtual ~AES128();

    size_t keySize() const override;

    bool setKey(const uint8_t *key, size_t len) override;

private:
    uint8_t sched[176];
};

class AES256 : public AESCommon {
public:
    AES256();
    virtual ~AES256();

    size_t keySize() const override;

    bool setKey(const uint8_t *key, size_t len) override;

private:
    uint8_t sched[240];
};

class AESTiny256 : public AES256 {
public:
    AESTiny256();
    virtual ~AESTiny256();
};

class AESSmall256 : public AESTiny256 {
public:
    AESSmall256();
    virtual ~AESSmall256();
};
