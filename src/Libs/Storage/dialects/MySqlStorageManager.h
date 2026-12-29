#ifndef QES_STORAGE_MYSQLSTORAGEMANAGER_H
#define QES_STORAGE_MYSQLSTORAGEMANAGER_H

#include "SqlStorageManager.h"

namespace Storage {

class MySqlStorageManager : public SqlStorageManager
{
protected:
    SharedSqlConnection create(const DBConfig& config) override;
    bool checkExists(const DBConfig& config) override;
};

} // namespace Storage

#endif // QES_STORAGE_MYSQLSTORAGEMANAGER_H
