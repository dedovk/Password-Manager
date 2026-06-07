#include "dao/EntriesDao.h"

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

EntriesDao::EntriesDao(Database *db) : db_(db) {}

bool EntriesDao::ensureSchema() {
    const char *sql =
        "CREATE TABLE IF NOT EXISTS Entries ("
        "id TEXT PRIMARY KEY,"
        "group_id TEXT,"
        "title TEXT,"
        "username_hint TEXT,"
        "encrypted_username BLOB,"
        "username_nonce BLOB,"
        "encrypted_password BLOB,"
        "password_nonce BLOB,"
        "encrypted_notes BLOB,"
        "notes_nonce BLOB,"
        "FOREIGN KEY(group_id) REFERENCES Groups(id) ON DELETE CASCADE"
        ");";
    return db_ && db_->exec(sql);
}

bool EntriesDao::insert(const VaultEntry &entry) {
    const char *sql =
        "INSERT INTO Entries (id, group_id, title, username_hint, encrypted_username, "
        "username_nonce, encrypted_password, password_nonce, encrypted_notes, notes_nonce) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, entry.id().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, entry.groupId().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, entry.title().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, entry.usernameHint().c_str(), -1, SQLITE_TRANSIENT);
    bindBlob(stmt, 5, entry.encryptedUsername());
    bindBlob(stmt, 6, entry.usernameNonce());
    bindBlob(stmt, 7, entry.encryptedPassword());
    bindBlob(stmt, 8, entry.passwordNonce());
    bindBlob(stmt, 9, entry.encryptedNotes());
    bindBlob(stmt, 10, entry.notesNonce());

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool EntriesDao::update(const VaultEntry &entry) {
    const char *sql =
        "UPDATE Entries SET group_id = ?, title = ?, username_hint = ?, "
        "encrypted_username = ?, username_nonce = ?, encrypted_password = ?, "
        "password_nonce = ?, encrypted_notes = ?, notes_nonce = ? WHERE id = ?;";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, entry.groupId().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, entry.title().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, entry.usernameHint().c_str(), -1, SQLITE_TRANSIENT);
    bindBlob(stmt, 4, entry.encryptedUsername());
    bindBlob(stmt, 5, entry.usernameNonce());
    bindBlob(stmt, 6, entry.encryptedPassword());
    bindBlob(stmt, 7, entry.passwordNonce());
    bindBlob(stmt, 8, entry.encryptedNotes());
    bindBlob(stmt, 9, entry.notesNonce());
    sqlite3_bind_text(stmt, 10, entry.id().c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool EntriesDao::remove(const std::string &id) {
    const char *sql = "DELETE FROM Entries WHERE id = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

std::vector<VaultEntry> EntriesDao::loadByGroup(const std::string &groupId) {
    std::vector<VaultEntry> entries;
    const char *sql =
        "SELECT id, group_id, title, username_hint, encrypted_username, username_nonce, "
        "encrypted_password, password_nonce, encrypted_notes, notes_nonce "
        "FROM Entries WHERE group_id = ?;";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return entries;
    }
    sqlite3_bind_text(stmt, 1, groupId.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *id = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        const char *group = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        const char *title = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
        const char *hint = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));

        VaultEntry entry(id ? id : "", group ? group : "", title ? title : "", hint ? hint : "");

        auto readBlob = [stmt](int col) {
            const unsigned char *blob =
                reinterpret_cast<const unsigned char *>(sqlite3_column_blob(stmt, col));
            int size = sqlite3_column_bytes(stmt, col);
            ByteVector out;
            if (blob && size > 0) {
                out.assign(blob, blob + size);
            }
            return out;
        };

        entry.setEncryptedUsername(readBlob(4), readBlob(5));
        entry.setEncryptedPassword(readBlob(6), readBlob(7));
        entry.setEncryptedNotes(readBlob(8), readBlob(9));
        entries.push_back(std::move(entry));
    }

    sqlite3_finalize(stmt);
    return entries;
}
