#pragma once

#include <string>

#include "core/Types.h"

class VaultField {
public:
    VaultField(std::string id, std::string entryId, std::string label);

    const std::string &id() const;
    const std::string &entryId() const;
    const std::string &label() const;

    void rename(const std::string &label);

    void setEncryptedValue(ByteVector ciphertext, ByteVector nonce);
    const ByteVector &encryptedValue() const;
    const ByteVector &valueNonce() const;

private:
    void validateLabel(const std::string &label) const;

    std::string id_;
    std::string entryId_;
    std::string label_;
    ByteVector encryptedValue_;
    ByteVector valueNonce_;
};
