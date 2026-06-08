#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/SecureBuffer.h"
#include "core/SecureString.h"
#include "crypto/CryptoService.h"
#include "dao/EntriesDao.h"
#include "dao/FieldsDao.h"
#include "dao/GroupsDao.h"
#include "dao/MetadataDao.h"
#include "db/Database.h"
#include "db/Migrations.h"

class VaultService
{
public:
    VaultService();

    bool openVault(const std::string &path);
    bool initNewVault(const SecureString &password);
    bool unlock(const SecureString &password);
    void lock();
    bool isUnlocked() const;

    bool changeMasterPassword(const SecureString &newPassword);

    VaultGroup createGroup(const std::string &name, const std::optional<std::string> &parentId);
    bool updateGroup(const VaultGroup &group);
    bool deleteGroup(const std::string &groupId);

    VaultEntry createEntry(const std::string &groupId, const std::string &title,
                           const std::string &usernameHint, const SecureString &username,
                           const SecureString &password, const SecureString &notes);
    bool updateEntry(const std::string &entryId, const std::string &groupId,
                     const std::string &title, const std::string &usernameHint,
                     const SecureString &username, const SecureString &password,
                     const SecureString &notes);
    bool deleteEntry(const std::string &entryId);

    VaultField createField(const std::string &entryId, const std::string &label,
                           const SecureString &value);
    bool updateField(const std::string &fieldId, const std::string &entryId,
                     const std::string &label, const SecureString &value);
    bool deleteField(const std::string &fieldId);

    std::vector<VaultEntry> listEntriesByGroup(const std::string &groupId);
    std::vector<VaultGroup> listGroups();

    bool decryptEntry(const VaultEntry &entry, SecureString &username,
                      SecureString &password, SecureString &notes) const;

private:
    Database db_;
    MetadataDao metadataDao_;
    GroupsDao groupsDao_;
    EntriesDao entriesDao_;
    FieldsDao fieldsDao_;

    std::optional<SecureBuffer> dek_;
};