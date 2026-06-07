#pragma once

#include <string>
#include <vector>

#include "db/Database.h"
#include "models/VaultEntry.h"

class EntriesDao {
public:
    explicit EntriesDao(Database *db);

    bool ensureSchema();
    bool insert(const VaultEntry &entry);
    bool update(const VaultEntry &entry);
    bool remove(const std::string &id);
    std::vector<VaultEntry> loadByGroup(const std::string &groupId);

private:
    Database *db_ = nullptr;
};
