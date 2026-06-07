#include "db/Migrations.h"

bool Migrations::migrate(Database *db, MetadataDao *metadataDao, MetadataRecord &record)
{
    if (!db || !metadataDao)
    {
        return false;
    }

    if (record.version > kSchemaVersion)
    {
        return false;
    }

    if (record.version == kSchemaVersion)
    {
        return true;
    }

    record.version = kSchemaVersion;
    return metadataDao->save(record);
}
