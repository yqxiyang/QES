#ifndef QES_STORAGE_ORM_COLUMN_H
#define QES_STORAGE_ORM_COLUMN_H

namespace Storage {

namespace ColumnFlag {
enum Value {
    None          = 0,
    PrimaryKey    = 1 << 0,
    AutoIncrement = 1 << 1,
    Unique        = 1 << 2,
    NotNull       = 1 << 3,
};
}

inline ColumnFlag::Value operator|(ColumnFlag::Value a, ColumnFlag::Value b) {
    return static_cast<ColumnFlag::Value>(static_cast<int>(a) | static_cast<int>(b));
}

} // namespace Storage

#endif // QES_STORAGE_ORM_COLUMN_H
