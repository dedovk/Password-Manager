#pragma once

#include <string>
#include <vector>

#include "core/SecureBuffer.h"
#include "core/SecureString.h"
#include "core/Types.h"

struct KdfParams {
    unsigned long long opslimit = 0;
    size_t memlimit = 0;
};

struct EncryptedBlob {
    ByteVector ciphertext;
    ByteVector nonce;
};

class CryptoService {
public:
    static KdfParams calibrateKdfParams(unsigned int targetMs);
    static SecureBuffer deriveKek(const SecureString &password, const ByteVector &salt,
                                  const KdfParams &params);

    // Додано параметр AAD (Additional Authenticated Data)
    static EncryptedBlob encrypt(const SecureBuffer &kek, const SecureBuffer &plaintext, const ByteVector &aad = {});
    static SecureBuffer decrypt(const SecureBuffer &kek, const EncryptedBlob &blob, const ByteVector &aad, bool &ok);

    static EncryptedBlob encryptCanary(const SecureBuffer &kek);
    static bool verifyCanary(const SecureBuffer &kek, const EncryptedBlob &canaryBlob);
};