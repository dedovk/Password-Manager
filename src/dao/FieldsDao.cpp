#include "dao/FieldsDao.h"

#include <sqlite3.h>

namespace {
void bindBlob(sqlite3_stmt *stmt, int index, const ByteVector &data) {
    if (data.empty()) {
        sqlite3_bind_blob(stmt, index, nullptr, 0, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_blob(stmt, index, data.data(), static_cast<int>(data.size()), SQLITE_TRANSIENT);
    }
}
}

FieldsDao::FieldsDao(Database *db) : db_(db) {}

bool FieldsDao::ensureSchema() {
    const char *sql =
        "CREATE TABLE IF NOT EXISTS Fields ("
        "id TEXT PRIMARY KEY,"
        "entry_id TEXT,"
        "label TEXT,"
        "encrypted_value BLOB,"
        "value_nonce BLOB,"
        "FOREIGN KEY(entry_id) REFERENCES Entries(id) ON DELETE CASCADE"
        ");";
    return db_ && db_->exec(sql);
}

bool FieldsDao::insert(const VaultField &field) {
    const char *sql =
        "INSERT INTO Fields (id, entry_id, label, encrypted_value, value_nonce) "
        "VALUES (?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, field.id().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, field.entryId().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, field.label().c_str(), -1, SQLITE_TRANSIENT);
    bindBlob(stmt, 4, field.encryptedValue());
    bindBlob(stmt, 5, field.valueNonce());

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool FieldsDao::update(const VaultField &field) {
    const char *sql =
        "UPDATE Fields SET label = ?, encrypted_value = ?, value_nonce = ? WHERE id = ?;";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, field.label().c_str(), -1, SQLITE_TRANSIENT);
    bindBlob(stmt, 2, field.encryptedValue());
    bindBlob(stmt, 3, field.valueNonce());
    sqlite3_bind_text(stmt, 4, field.id().c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool FieldsDao::remove(const std::string &id) {
    const char *sql = "DELETE FROM Fields WHERE id = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

std::vector<VaultField> FieldsDao::loadByEntry(const std::string &entryId) {
    std::vector<VaultField> fields;
    const char *sql =
        "SELECT id, entry_id, label, encrypted_value, value_nonce "
        "FROM Fields WHERE entry_id = ?;";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return fields;
    }
    sqlite3_bind_text(stmt, 1, entryId.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *id = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        const char *entry = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        const char *label = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));

        VaultField field(id ? id : "", entry ? entry : "", label ? label : "");

        const unsigned char *valueBlob =
            reinterpret_cast<const unsigned char *>(sqlite3_column_blob(stmt, 3));
        int valueSize = sqlite3_column_bytes(stmt, 3);
        ByteVector value;
        if (valueBlob && valueSize > 0) {
            value.assign(valueBlob, valueBlob + valueSize);
        }

        const unsigned char *nonceBlob =
            reinterpret_cast<const unsigned char *>(sqlite3_column_blob(stmt, 4));
        int nonceSize = sqlite3_column_bytes(stmt, 4);
        ByteVector nonce;
        if (nonceBlob && nonceSize > 0) {
            nonce.assign(nonceBlob, nonceBlob + nonceSize);
        }

        field.setEncryptedValue(std::move(value), std::move(nonce));
        fields.push_back(std::move(field));
    }

    sqlite3_finalize(stmt);
    return fields;
}
