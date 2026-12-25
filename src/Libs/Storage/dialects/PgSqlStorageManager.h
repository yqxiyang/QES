#ifndef QES_STORAGE_PGSQLSTORAGEMANAGER_H
#define QES_STORAGE_PGSQLSTORAGEMANAGER_H

#include "SqlStorageManager.h"

namespace Storage {

class PgSqlStorageManager : public SqlStorageManager
{
protected:
    SharedSqlConnection create(const DBConfig& config) override;
    bool checkExists(const DBConfig& config) override;
};

} // namespace Storage

#endif // QES_STORAGE_PGSQLSTORAGEMANAGER_H
