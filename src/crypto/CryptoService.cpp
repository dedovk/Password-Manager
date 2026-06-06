#include "crypto/CryptoService.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <sodium.h>

namespace
{
    constexpr const char *kCanaryText = "VAULT_OPEN";
    constexpr size_t kPaddingBlockSize = 32;
}

KdfParams CryptoService::calibrateKdfParams(unsigned int targetMs)
{
    KdfParams params;
    params.opslimit = crypto_pwhash_OPSLIMIT_INTERACTIVE;
    params.memlimit = crypto_pwhash_MEMLIMIT_INTERACTIVE;

    ByteVector salt(crypto_pwhash_SALTBYTES, 0U);
    randombytes_buf(salt.data(), salt.size());
    std::array<unsigned char, kKekBytes> out{};
    const char *password = "calibration";
    const size_t passLen = std::strlen(password);

    unsigned long long ops = params.opslimit;
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        auto start = std::chrono::steady_clock::now();
        int rc = crypto_pwhash(out.data(), out.size(), password, passLen, salt.data(), ops,
                               params.memlimit, crypto_pwhash_ALG_ARGON2ID13);
        auto end = std::chrono::steady_clock::now();
        if (rc != 0)
        {
            params.opslimit = crypto_pwhash_OPSLIMIT_INTERACTIVE;
            params.memlimit = crypto_pwhash_MEMLIMIT_INTERACTIVE;
            return params;
        }

        auto elapsedMs =
            std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        if (elapsedMs < static_cast<long long>(targetMs / 2))
        {
            ops = std::min<unsigned long long>(ops * 2, crypto_pwhash_OPSLIMIT_MAX);
        }
        else if (elapsedMs > static_cast<long long>(targetMs * 2))
        {
            ops = std::max<unsigned long long>(ops / 2, crypto_pwhash_OPSLIMIT_MIN);
        }
        else
        {
            break;
        }
    }

    params.opslimit = ops;
    if (params.opslimit < crypto_pwhash_OPSLIMIT_MIN)
    {
        params.opslimit = crypto_pwhash_OPSLIMIT_MIN;
    }
    if (params.memlimit < crypto_pwhash_MEMLIMIT_MIN)
    {
        params.memlimit = crypto_pwhash_MEMLIMIT_MIN;
    }

    return params;
}

SecureBuffer CryptoService::deriveKek(const SecureString &password, const ByteVector &salt,
                                      const KdfParams &params)
{
    SecureBuffer kek(kKekBytes);
    if (crypto_pwhash(kek.data(), kek.size(),
                      reinterpret_cast<const char *>(password.data()),
                      password.size(),
                      salt.data(),
                      params.opslimit,
                      params.memlimit,
                      crypto_pwhash_ALG_ARGON2ID13) != 0)
    {
        kek.clear();
    }
    return kek;
}

EncryptedBlob CryptoService::encrypt(const SecureBuffer &kek, const SecureBuffer &plaintext, const ByteVector &aad)
{
    EncryptedBlob blob;
    blob.nonce.resize(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES, 0U);
    randombytes_buf(blob.nonce.data(), blob.nonce.size());

    size_t maxPaddedLen = plaintext.size() + kPaddingBlockSize;
    SecureBuffer padded(maxPaddedLen);
    std::memcpy(padded.data(), plaintext.data(), plaintext.size());

    size_t paddedLen = 0;
    if (sodium_pad(&paddedLen, padded.data(), plaintext.size(), kPaddingBlockSize, maxPaddedLen) != 0)
    {
        return EncryptedBlob{};
    }

    blob.ciphertext.resize(paddedLen + crypto_aead_xchacha20poly1305_ietf_ABYTES, 0U);
    unsigned long long ciphertextLen = 0;

    const unsigned char *aad_ptr = aad.empty() ? nullptr : aad.data();
    unsigned long long aad_len = aad.size();

    crypto_aead_xchacha20poly1305_ietf_encrypt(
        blob.ciphertext.data(), &ciphertextLen,
        padded.data(), paddedLen,
        aad_ptr, aad_len,
        nullptr,
        blob.nonce.data(),
        kek.data());

    blob.ciphertext.resize(static_cast<size_t>(ciphertextLen));
    return blob;
}

SecureBuffer CryptoService::decrypt(const SecureBuffer &kek, const EncryptedBlob &blob, const ByteVector &aad, bool &ok)
{
    ok = false;
    if (blob.ciphertext.size() < crypto_aead_xchacha20poly1305_ietf_ABYTES)
    {
        return SecureBuffer();
    }

    SecureBuffer paddedPlaintext(blob.ciphertext.size() - crypto_aead_xchacha20poly1305_ietf_ABYTES);
    unsigned long long decryptedLen = 0;

    const unsigned char *aad_ptr = aad.empty() ? nullptr : aad.data();
    unsigned long long aad_len = aad.size();

    if (crypto_aead_xchacha20poly1305_ietf_decrypt(
            paddedPlaintext.data(), &decryptedLen,
            nullptr,
            blob.ciphertext.data(), blob.ciphertext.size(),
            aad_ptr, aad_len,
            blob.nonce.data(),
            kek.data()) != 0)
    {
        return SecureBuffer();
    }

    size_t unpaddedLen = 0;
    if (sodium_unpad(&unpaddedLen, paddedPlaintext.data(), decryptedLen, kPaddingBlockSize) != 0)
    {
        return SecureBuffer();
    }

    SecureBuffer finalPlaintext(unpaddedLen);
    std::memcpy(finalPlaintext.data(), paddedPlaintext.data(), unpaddedLen);
    ok = true;
    return finalPlaintext;
}

EncryptedBlob CryptoService::encryptCanary(const SecureBuffer &kek)
{
    SecureBuffer canary = SecureBuffer::fromBytes(
        reinterpret_cast<const unsigned char *>(kCanaryText),
        std::strlen(kCanaryText));
    ByteVector aad;
    return encrypt(kek, canary, aad);
}

bool CryptoService::verifyCanary(const SecureBuffer &kek, const EncryptedBlob &canaryBlob)
{
    bool ok = false;
    ByteVector aad;
    SecureBuffer plaintext = decrypt(kek, canaryBlob, aad, ok);
    if (!ok)
    {
        return false;
    }
    const char *expected = kCanaryText;
    size_t expectedLen = std::strlen(expected);
    if (plaintext.size() != expectedLen)
    {
        return false;
    }
    return sodium_memcmp(plaintext.data(), expected, expectedLen) == 0;
}