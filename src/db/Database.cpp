#include "db/Database.h"

Database::Database() = default;

Database::~Database() {
    close();
}

bool Database::open(const std::string &path) {
    if (db_) {
        return true;
    }
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        return false;
    }
    if (!exec("PRAGMA foreign_keys = ON;")) {
        close();
        return false;
    }
    return true;
}

void Database::close() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

sqlite3 *Database::handle() {
    return db_;
}

bool Database::exec(const std::string &sql) {
    char *errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (errMsg) {
        sqlite3_free(errMsg);
    }
    return rc == SQLITE_OK;
}
