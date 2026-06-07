#include "dao/GroupsDao.h"

#include <sqlite3.h>

GroupsDao::GroupsDao(Database *db) : db_(db) {}

bool GroupsDao::ensureSchema() {
    const char *sql =
        "CREATE TABLE IF NOT EXISTS Groups ("
        "id TEXT PRIMARY KEY,"
        "parent_id TEXT NULL,"
        "name TEXT"
        ");";
    return db_ && db_->exec(sql);
}

bool GroupsDao::insert(const VaultGroup &group) {
    const char *sql =
        "INSERT INTO Groups (id, parent_id, name) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, group.id().c_str(), -1, SQLITE_TRANSIENT);
    if (group.parentId().has_value()) {
        sqlite3_bind_text(stmt, 2, group.parentId()->c_str(), -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 2);
    }
    sqlite3_bind_text(stmt, 3, group.name().c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool GroupsDao::update(const VaultGroup &group) {
    const char *sql = "UPDATE Groups SET parent_id = ?, name = ? WHERE id = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    if (group.parentId().has_value()) {
        sqlite3_bind_text(stmt, 1, group.parentId()->c_str(), -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 1);
    }
    sqlite3_bind_text(stmt, 2, group.name().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, group.id().c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool GroupsDao::remove(const std::string &id) {
    const char *sql = "DELETE FROM Groups WHERE id = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

std::vector<VaultGroup> GroupsDao::loadAll() {
    std::vector<VaultGroup> groups;
    const char *sql = "SELECT id, parent_id, name FROM Groups;";
    sqlite3_stmt *stmt = nullptr;
    if (!db_ || sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return groups;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *id = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        const char *parent = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        const char *name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
        std::optional<std::string> parentId;
        if (parent) {
            parentId = std::string(parent);
        }
        groups.emplace_back(id ? id : "", parentId, name ? name : "");
    }

    sqlite3_finalize(stmt);
    return groups;
}
