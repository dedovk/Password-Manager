#include "models/VaultEntry.h"

#include <stdexcept>

VaultEntry::VaultEntry(std::string id, std::string groupId, std::string title,
                       std::string usernameHint)
    : id_(std::move(id)), groupId_(std::move(groupId)), usernameHint_(std::move(usernameHint)) {
    validateTitle(title);
    title_ = std::move(title);
}

const std::string &VaultEntry::id() const {
    return id_;
}

const std::string &VaultEntry::groupId() const {
    return groupId_;
}

const std::string &VaultEntry::title() const {
    return title_;
}

const std::string &VaultEntry::usernameHint() const {
    return usernameHint_;
}

void VaultEntry::rename(const std::string &title) {
    validateTitle(title);
    title_ = title;
}

void VaultEntry::setUsernameHint(const std::string &hint) {
    usernameHint_ = hint;
}

void VaultEntry::setEncryptedUsername(ByteVector ciphertext, ByteVector nonce) {
    encryptedUsername_ = std::move(ciphertext);
    usernameNonce_ = std::move(nonce);
}

void VaultEntry::setEncryptedPassword(ByteVector ciphertext, ByteVector nonce) {
    encryptedPassword_ = std::move(ciphertext);
    passwordNonce_ = std::move(nonce);
}

void VaultEntry::setEncryptedNotes(ByteVector ciphertext, ByteVector nonce) {
    encryptedNotes_ = std::move(ciphertext);
    notesNonce_ = std::move(nonce);
}

const ByteVector &VaultEntry::encryptedUsername() const {
    return encryptedUsername_;
}

const ByteVector &VaultEntry::usernameNonce() const {
    return usernameNonce_;
}

const ByteVector &VaultEntry::encryptedPassword() const {
    return encryptedPassword_;
}

const ByteVector &VaultEntry::passwordNonce() const {
    return passwordNonce_;
}

const ByteVector &VaultEntry::encryptedNotes() const {
    return encryptedNotes_;
}

const ByteVector &VaultEntry::notesNonce() const {
    return notesNonce_;
}

void VaultEntry::validateTitle(const std::string &title) const {
    if (title.empty()) {
        throw std::invalid_argument("Entry title cannot be empty");
    }
}
