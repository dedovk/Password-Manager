#pragma once

#include <string>
#include <vector>

#include "db/Database.h"
#include "models/VaultField.h"

class FieldsDao {
public:
    explicit FieldsDao(Database *db);

    bool ensureSchema();
    bool insert(const VaultField &field);
    bool update(const VaultField &field);
    bool remove(const std::string &id);
    std::vector<VaultField> loadByEntry(const std::string &entryId);

private:
    Database *db_ = nullptr;
};
