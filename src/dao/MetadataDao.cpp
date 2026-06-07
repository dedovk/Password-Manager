#include "dao/MetadataDao.h"

#include <sqlite3.h>

namespace
{
    ByteVector readBlob(sqlite3_stmt *stmt, int column)
    {
        const unsigned char *blob =
            reinterpret_cast<const unsigned char *>(sqlite3_column_blob(stmt, column));
        int size = sqlite3_column_bytes(stmt, column);
        ByteVector out;
        if (blob && size > 0)
        {
            out.assign(blob, blob + size);
        }
        return out;
    }

    void bindBlob(sqlite3_stmt *stmt, int index, const ByteVector &data)
    {
        if (data.empty())
        {
            sqlite3_bind_blob(stmt, index, nullptr, 0, SQLITE_TRANSIENT);
        }
        else
        {
            sqlite3_bind_blob(stmt, index, data.data(), static_cast<int>(data.size()),
                              SQLITE_TRANSIENT);
        }
    }
}

MetadataDao::MetadataDao(Database *db) : db_(db) {}

bool MetadataDao::ensureSchema()
{
    const char *sql =
        "CREATE TABLE IF NOT EXISTS Metadata ("
        "id INTEGER PRIMARY KEY,"
        "salt BLOB,"
        "opslimit INTEGER,"
        "memlimit INTEGER,"
        "version INTEGER,"
        "canary_blob BLOB,"
        "canary_nonce BLOB,"
        "dek_blob BLOB,"
        "dek_nonce BLOB"
        ");";
    return db_ && db_->exec(sql);
}

bool MetadataDao::load(MetadataRecord &out)
{
    const char *sql =
        "SELECT salt, opslimit, memlimit, version, canary_blob, canary_nonce, dek_blob, dek_nonce "
        "FROM Metadata WHERE id = 1 LIMIT 1;";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return false;
    }

    bool ok = false;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        out.salt = readBlob(stmt, 0);
        out.kdf.opslimit = static_cast<unsigned long long>(sqlite3_column_int64(stmt, 1));
        out.kdf.memlimit = static_cast<size_t>(sqlite3_column_int64(stmt, 2));
        out.version = sqlite3_column_int(stmt, 3);
        out.canary.ciphertext = readBlob(stmt, 4);
        out.canary.nonce = readBlob(stmt, 5);
        out.encryptedDek.ciphertext = readBlob(stmt, 6);
        out.encryptedDek.nonce = readBlob(stmt, 7);
        ok = true;
    }

    sqlite3_finalize(stmt);
    return ok;
}

bool MetadataDao::save(const MetadataRecord &record)
{
    const char *sql =
        "INSERT OR REPLACE INTO Metadata "
        "(id, salt, opslimit, memlimit, version, canary_blob, canary_nonce, dek_blob, dek_nonce) "
        "VALUES (1, ?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return false;
    }

    bindBlob(stmt, 1, record.salt);
    sqlite3_bind_int64(stmt, 2, static_cast<sqlite3_int64>(record.kdf.opslimit));
    sqlite3_bind_int64(stmt, 3, static_cast<sqlite3_int64>(record.kdf.memlimit));
    sqlite3_bind_int(stmt, 4, record.version);
    bindBlob(stmt, 5, record.canary.ciphertext);
    bindBlob(stmt, 6, record.canary.nonce);
    bindBlob(stmt, 7, record.encryptedDek.ciphertext);
    bindBlob(stmt, 8, record.encryptedDek.nonce);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}