
#include "MeshCryptoPKI.h"

namespace libmeshtastic_leaf {

MeshCryptoPKI::MeshCryptoPKI() {
}

MeshCryptoPKI::~MeshCryptoPKI() {
}

bool MeshCryptoPKI::generateKeyPair(uint8_t pubKey[32], uint8_t privKey[32]) {
    bool returnValue;
    return 0;
}

bool MeshCryptoPKI::isUsablePublicKey(const uint8_t pubKey[32]) {
    bool returnValue;
    return 0;
}

bool MeshCryptoPKI::regeneratePublicKey(uint8_t pubKey[32],
                                  const uint8_t privKey[32]) {
    bool returnValue;
    return 0;
}

void MeshCryptoPKI::setPrivateKey(const uint8_t privKey[32]) {
}

bool MeshCryptoPKI::signPayload(NodeNum fromNode, PacketId packetId, uint32_t portnum,
                   const uint8_t *payload, size_t payloadLen,
                   uint8_t signature[64]) {
    bool returnValue;
    return 0;
}

bool MeshCryptoPKI::verifyPayload(const uint8_t pubKey[32], NodeNum fromNode,
                            PacketId packetId, uint32_t portnum,
                            const uint8_t *payload, size_t payloadLen,
                            const uint8_t signature[64]) {
    bool returnValue;
    return 0;
}

void MeshCryptoPKI::initNonce(NodeNum fromNode, uint64_t packetId,
                        uint32_t extraNonce, uint8_t nonce[13]) {
}

bool MeshCryptoPKI::hasPrivateKey() const {
    bool returnValue;
    return 0;
}

bool MeshCryptoPKI::encrypt(NodeNum toNode, NodeNum fromNode, const uint8_t remotePublic[32],
               uint64_t packetId, const uint8_t *plain, size_t plainLen,
               uint8_t *crypt) {
    bool returnValue;
    return 0;
}

bool MeshCryptoPKI::decrypt(NodeNum fromNode, const uint8_t remotePublic[32],
               uint64_t packetId, const uint8_t *crypt, size_t cryptLen,
               uint8_t *plain) {
    bool returnValue;
    return 0;
}

bool MeshCryptoPKI::deriveSharedKey(const uint8_t remotePublic[32], uint8_t sharedKey[32]) {
    bool returnValue;
    return 0;
}

void MeshCryptoPKI::sha256Hash(uint8_t *data, size_t len) {
}

}
