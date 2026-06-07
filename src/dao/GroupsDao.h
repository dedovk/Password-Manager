#pragma once

#include <optional>
#include <string>
#include <vector>

#include "db/Database.h"
#include "models/VaultGroup.h"

class GroupsDao {
public:
    explicit GroupsDao(Database *db);

    bool ensureSchema();
    bool insert(const VaultGroup &group);
    bool update(const VaultGroup &group);
    bool remove(const std::string &id);
    std::vector<VaultGroup> loadAll();

private:
    Database *db_ = nullptr;
};
