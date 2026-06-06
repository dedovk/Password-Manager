#include "models/VaultField.h"

#include <stdexcept>

VaultField::VaultField(std::string id, std::string entryId, std::string label)
    : id_(std::move(id)), entryId_(std::move(entryId)) {
    validateLabel(label);
    label_ = std::move(label);
}

const std::string &VaultField::id() const {
    return id_;
}

const std::string &VaultField::entryId() const {
    return entryId_;
}

const std::string &VaultField::label() const {
    return label_;
}

void VaultField::rename(const std::string &label) {
    validateLabel(label);
    label_ = label;
}

void VaultField::setEncryptedValue(ByteVector ciphertext, ByteVector nonce) {
    encryptedValue_ = std::move(ciphertext);
    valueNonce_ = std::move(nonce);
}

const ByteVector &VaultField::encryptedValue() const {
    return encryptedValue_;
}

const ByteVector &VaultField::valueNonce() const {
    return valueNonce_;
}

void VaultField::validateLabel(const std::string &label) const {
    if (label.empty()) {
        throw std::invalid_argument("Field label cannot be empty");
    }
}
