#pragma once

#include "dao/MetadataDao.h"
#include "db/Database.h"

namespace Migrations {
constexpr int kSchemaVersion = 1;

bool migrate(Database *db, MetadataDao *metadataDao, MetadataRecord &record);
}
