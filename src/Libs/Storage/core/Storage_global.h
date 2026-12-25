#ifndef QES_STORAGE_GLOBAL_H
#define QES_STORAGE_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(STORAGE_LIBRARY)
#  define STORAGE_EXPORT Q_DECL_EXPORT
#else
#  define STORAGE_EXPORT Q_DECL_IMPORT
#endif

#endif // QES_STORAGE_GLOBAL_H
