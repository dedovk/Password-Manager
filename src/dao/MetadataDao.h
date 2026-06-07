#pragma once

#include <string>
#include <vector>

#include "core/Types.h"
#include "crypto/CryptoService.h"
#include "db/Database.h"

struct MetadataRecord
{
    ByteVector salt;
    KdfParams kdf;
    int version = 1;
    EncryptedBlob canary;
    EncryptedBlob encryptedDek;

    class MetadataDao
    {
    public:
        explicit MetadataDao(Database *db);

        bool ensureSchema();
        bool load(MetadataRecord &out);
        bool save(const MetadataRecord &record);

    private:
        Database *db_ = nullptr;
    };