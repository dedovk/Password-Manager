#pragma once

#include <string>

#include "core/Types.h"

class VaultEntry {
public:
    VaultEntry(std::string id, std::string groupId, std::string title,
               std::string usernameHint);

    const std::string &id() const;
    const std::string &groupId() const;
    const std::string &title() const;
    const std::string &usernameHint() const;

    void rename(const std::string &title);
    void setUsernameHint(const std::string &hint);

    void setEncryptedUsername(ByteVector ciphertext, ByteVector nonce);
    void setEncryptedPassword(ByteVector ciphertext, ByteVector nonce);
    void setEncryptedNotes(ByteVector ciphertext, ByteVector nonce);

    const ByteVector &encryptedUsername() const;
    const ByteVector &usernameNonce() const;
    const ByteVector &encryptedPassword() const;
    const ByteVector &passwordNonce() const;
    const ByteVector &encryptedNotes() const;
    const ByteVector &notesNonce() const;

private:
    void validateTitle(const std::string &title) const;

    std::string id_;
    std::string groupId_;
    std::string title_;
    std::string usernameHint_;
    ByteVector encryptedUsername_;
    ByteVector usernameNonce_;
    ByteVector encryptedPassword_;
    ByteVector passwordNonce_;
    ByteVector encryptedNotes_;
    ByteVector notesNonce_;
};
