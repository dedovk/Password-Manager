#pragma once

#include <sqlite3.h>

#include <string>

class Database {
public:
    Database();
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;
    ~Database();

    bool open(const std::string &path);
    void close();
    sqlite3 *handle();
    bool exec(const std::string &sql);

private:
    sqlite3 *db_ = nullptr;
};
