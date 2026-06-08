#include "service/VaultService.h"

#include <array>
#include <iomanip>
#include <sstream>

#include <sodium.h>

namespace
{
    std::string generateId()
    {
        std::array<unsigned char, 16> bytes{};
        randombytes_buf(bytes.data(), bytes.size());

        std::ostringstream oss;
        oss << std::hex;
        for (unsigned char value : bytes)
        {
            oss.width(2);
            oss.fill('0');
            oss << static_cast<int>(value);
        }
        return oss.str();
    }

    ByteVector makeAad(const std::string &entityId, const std::string &fieldName)
    {
        std::string s = entityId + "|" + fieldName;
        return ByteVector(s.begin(), s.end());
    }

    EncryptedBlob encryptSecure(const SecureBuffer &key, const SecureString &value, const ByteVector &aad)
    {
        if (value.empty())
        {
            return EncryptedBlob{};
        }
        SecureBuffer buf = value.toBuffer();
        return CryptoService::encrypt(key, buf, aad);
    }

    SecureString toSecureString(const SecureBuffer &buffer)
    {
        SecureString out;
        if (!buffer.empty())
        {
            out.appendBytes(buffer.data(), buffer.size());
        }
        return out;
    }

    bool decryptOptional(const SecureBuffer &key, const EncryptedBlob &blob, const ByteVector &aad, SecureString &out)
    {
        if (blob.ciphertext.empty())
        {
            out.clear();
            return true;
        }
        bool ok = false;
        SecureBuffer plaintext = CryptoService::decrypt(key, blob, aad, ok);
        if (!ok)
        {
            return false;
        }
        out = toSecureString(plaintext);
        return true;
    }
}

VaultService::VaultService()
    : metadataDao_(&db_), groupsDao_(&db_), entriesDao_(&db_), fieldsDao_(&db_) {}

bool VaultService::openVault(const std::string &path)
{
    return db_.open(path);
}

bool VaultService::initNewVault(const SecureString &password)
{
    if (!metadataDao_.ensureSchema() || !groupsDao_.ensureSchema() ||
        !entriesDao_.ensureSchema() || !fieldsDao_.ensureSchema())
    {
        return false;
    }

    MetadataRecord record;
    record.salt.resize(crypto_pwhash_SALTBYTES, 0U);
    randombytes_buf(record.salt.data(), record.salt.size());
    record.kdf = CryptoService::calibrateKdfParams(200);
    record.version = Migrations::kSchemaVersion;

    SecureBuffer kek = CryptoService::deriveKek(password, record.salt, record.kdf);
    if (kek.empty())
        return false;

    SecureBuffer dek(kKekBytes);
    randombytes_buf(dek.data(), dek.size());

    ByteVector dekAad = {'D', 'E', 'K'};
    record.encryptedDek = CryptoService::encrypt(kek, dek, dekAad);
    record.canary = CryptoService::encryptCanary(kek);

    if (!metadataDao_.save(record))
    {
        return false;
    }

    dek_ = std::move(dek);
    return true;
}

bool VaultService::unlock(const SecureString &password)
{
    MetadataRecord record;
    if (!metadataDao_.ensureSchema() || !metadataDao_.load(record))
    {
        return false;
    }
    if (!Migrations::migrate(&db_, &metadataDao_, record))
    {
        return false;
    }

    SecureBuffer kek = CryptoService::deriveKek(password, record.salt, record.kdf);
    if (kek.empty())
        return false;

    if (!CryptoService::verifyCanary(kek, record.canary))
    {
        return false;
    }

    bool ok = false;
    ByteVector dekAad = {'D', 'E', 'K'};
    SecureBuffer dek = CryptoService::decrypt(kek, record.encryptedDek, dekAad, ok);
    if (!ok)
        return false;

    dek_ = std::move(dek);
    return true;
}

bool VaultService::changeMasterPassword(const SecureString &newPassword)
{
    if (!dek_.has_value())
        return false;

    MetadataRecord record;
    if (!metadataDao_.load(record))
        return false;

    record.salt.resize(crypto_pwhash_SALTBYTES, 0U);
    randombytes_buf(record.salt.data(), record.salt.size());
    record.kdf = CryptoService::calibrateKdfParams(200);

    SecureBuffer newKek = CryptoService::deriveKek(newPassword, record.salt, record.kdf);
    if (newKek.empty())
        return false;

    ByteVector dekAad = {'D', 'E', 'K'};
    record.encryptedDek = CryptoService::encrypt(newKek, *dek_, dekAad);
    record.canary = CryptoService::encryptCanary(newKek);

    return metadataDao_.save(record);
}

void VaultService::lock()
{
    dek_.reset();
    db_.close();
}

bool VaultService::isUnlocked() const
{
    return dek_.has_value();
}

VaultGroup VaultService::createGroup(const std::string &name,
                                     const std::optional<std::string> &parentId)
{
    VaultGroup group(generateId(), parentId, name);
    groupsDao_.insert(group);
    return group;
}

bool VaultService::updateGroup(const VaultGroup &group)
{
    return groupsDao_.update(group);
}

bool VaultService::deleteGroup(const std::string &groupId)
{
    return groupsDao_.remove(groupId);
}

VaultEntry VaultService::createEntry(const std::string &groupId, const std::string &title,
                                     const std::string &usernameHint,
                                     const SecureString &username,
                                     const SecureString &password,
                                     const SecureString &notes)
{
    VaultEntry entry(generateId(), groupId, title, usernameHint);
    if (!dek_.has_value())
    {
        return entry;
    }

    EncryptedBlob user = encryptSecure(*dek_, username, makeAad(entry.id(), "username"));
    EncryptedBlob pass = encryptSecure(*dek_, password, makeAad(entry.id(), "password"));
    EncryptedBlob note = encryptSecure(*dek_, notes, makeAad(entry.id(), "notes"));

    entry.setEncryptedUsername(std::move(user.ciphertext), std::move(user.nonce));
    entry.setEncryptedPassword(std::move(pass.ciphertext), std::move(pass.nonce));
    entry.setEncryptedNotes(std::move(note.ciphertext), std::move(note.nonce));

    entriesDao_.insert(entry);
    return entry;
}

bool VaultService::updateEntry(const std::string &entryId, const std::string &groupId,
                               const std::string &title, const std::string &usernameHint,
                               const SecureString &username, const SecureString &password,
                               const SecureString &notes)
{
    VaultEntry entry(entryId, groupId, title, usernameHint);
    if (!dek_.has_value())
    {
        return false;
    }

    EncryptedBlob user = encryptSecure(*dek_, username, makeAad(entry.id(), "username"));
    EncryptedBlob pass = encryptSecure(*dek_, password, makeAad(entry.id(), "password"));
    EncryptedBlob note = encryptSecure(*dek_, notes, makeAad(entry.id(), "notes"));

    entry.setEncryptedUsername(std::move(user.ciphertext), std::move(user.nonce));
    entry.setEncryptedPassword(std::move(pass.ciphertext), std::move(pass.nonce));
    entry.setEncryptedNotes(std::move(note.ciphertext), std::move(note.nonce));

    return entriesDao_.update(entry);
}

bool VaultService::deleteEntry(const std::string &entryId)
{
    return entriesDao_.remove(entryId);
}

VaultField VaultService::createField(const std::string &entryId, const std::string &label,
                                     const SecureString &value)
{
    VaultField field(generateId(), entryId, label);
    if (!dek_.has_value())
    {
        return field;
    }

    EncryptedBlob blob = encryptSecure(*dek_, value, makeAad(field.id(), "value"));
    field.setEncryptedValue(std::move(blob.ciphertext), std::move(blob.nonce));
    fieldsDao_.insert(field);
    return field;
}

bool VaultService::updateField(const std::string &fieldId, const std::string &entryId,
                               const std::string &label, const SecureString &value)
{
    VaultField field(fieldId, entryId, label);
    if (!dek_.has_value())
    {
        return false;
    }

    EncryptedBlob blob = encryptSecure(*dek_, value, makeAad(field.id(), "value"));
    field.setEncryptedValue(std::move(blob.ciphertext), std::move(blob.nonce));
    return fieldsDao_.update(field);
}

bool VaultService::deleteField(const std::string &fieldId)
{
    return fieldsDao_.remove(fieldId);
}

std::vector<VaultEntry> VaultService::listEntriesByGroup(const std::string &groupId)
{
    return entriesDao_.loadByGroup(groupId);
}

std::vector<VaultGroup> VaultService::listGroups()
{
    return groupsDao_.loadAll();
}

bool VaultService::decryptEntry(const VaultEntry &entry, SecureString &username,
                                SecureString &password, SecureString &notes) const
{
    if (!dek_.has_value())
    {
        return false;
    }

    EncryptedBlob user{entry.encryptedUsername(), entry.usernameNonce()};
    EncryptedBlob pass{entry.encryptedPassword(), entry.passwordNonce()};
    EncryptedBlob note{entry.encryptedNotes(), entry.notesNonce()};

    if (!decryptOptional(*dek_, user, makeAad(entry.id(), "username"), username) ||
        !decryptOptional(*dek_, pass, makeAad(entry.id(), "password"), password) ||
        !decryptOptional(*dek_, note, makeAad(entry.id(), "notes"), notes))
    {
        return false;
    }
    return true;
}