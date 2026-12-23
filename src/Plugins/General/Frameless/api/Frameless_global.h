#ifndef FRAMELESS_GLOBAL_H
#define FRAMELESS_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(FRAMELESS_LIBRARY)
#  define FRAMELESS_EXPORT Q_DECL_EXPORT
#else
#  define FRAMELESS_EXPORT Q_DECL_IMPORT
#endif

#endif // FRAMELESS_GLOBAL_H
