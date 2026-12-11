/****************************************************************************
** Meta object code from reading C++ file 'UiDemoPlugin.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../UiDemoPlugin.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qplugin.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'UiDemoPlugin.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_UiDemoPlugin_t {
    QByteArrayData data[1];
    char stringdata0[13];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_UiDemoPlugin_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_UiDemoPlugin_t qt_meta_stringdata_UiDemoPlugin = {
    {
QT_MOC_LITERAL(0, 0, 12) // "UiDemoPlugin"

    },
    "UiDemoPlugin"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_UiDemoPlugin[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       0,    0, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

       0        // eod
};

void UiDemoPlugin::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    Q_UNUSED(_o);
    Q_UNUSED(_id);
    Q_UNUSED(_c);
    Q_UNUSED(_a);
}

QT_INIT_METAOBJECT const QMetaObject UiDemoPlugin::staticMetaObject = { {
    QMetaObject::SuperData::link<QES::Plugin::staticMetaObject>(),
    qt_meta_stringdata_UiDemoPlugin.data,
    qt_meta_data_UiDemoPlugin,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *UiDemoPlugin::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *UiDemoPlugin::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_UiDemoPlugin.stringdata0))
        return static_cast<void*>(this);
    return QES::Plugin::qt_metacast(_clname);
}

int UiDemoPlugin::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QES::Plugin::qt_metacall(_c, _id, _a);
    return _id;
}

QT_PLUGIN_METADATA_SECTION
static constexpr unsigned char qt_pluginMetaData[] = {
    'Q', 'T', 'M', 'E', 'T', 'A', 'D', 'A', 'T', 'A', ' ', '!',
    // metadata version, Qt version, architectural requirements
    0, QT_VERSION_MAJOR, QT_VERSION_MINOR, qPluginArchRequirements(),
    0xbf, 
    // "IID"
    0x02,  0x78,  0x29,  'c',  'o',  'm',  '.',  'e', 
    'x',  'a',  'm',  'p',  'l',  'e',  '.',  'I', 
    'n',  'd',  'u',  's',  't',  'r',  'i',  'a', 
    'l',  'C',  'o',  'n',  't',  'r',  'o',  'l', 
    '.',  'I',  'P',  'l',  'u',  'g',  'i',  'n', 
    '/',  '1',  '.',  '0', 
    // "className"
    0x03,  0x6c,  'U',  'i',  'D',  'e',  'm',  'o', 
    'P',  'l',  'u',  'g',  'i',  'n', 
    // "MetaData"
    0x04,  0xa4,  0x67,  'd',  'e',  'p',  'e',  'n', 
    'd',  's',  0x81,  0x6b,  'U',  'i',  'F',  'r', 
    'a',  'm',  'e',  'w',  'o',  'r',  'k',  0x6b, 
    'd',  'e',  's',  'c',  'r',  'i',  'p',  't', 
    'i',  'o',  'n',  0x78,  0x48,  uchar('\xe4'), uchar('\xb8'), uchar('\xbb'),
    uchar('\xe7'), uchar('\x95'), uchar('\x8c'), uchar('\xe9'), uchar('\x9d'), uchar('\xa2'), uchar('\xe6'), uchar('\xa1'),
    uchar('\x86'), uchar('\xe6'), uchar('\x9e'), uchar('\xb6'), uchar('\xe7'), uchar('\xa4'), uchar('\xba'), uchar('\xe4'),
    uchar('\xbe'), uchar('\x8b'), uchar('\xe6'), uchar('\x8f'), uchar('\x92'), uchar('\xe4'), uchar('\xbb'), uchar('\xb6'),
    uchar('\xef'), uchar('\xbc'), uchar('\x9a'), uchar('\xe8'), uchar('\x8f'), uchar('\x9c'), uchar('\xe5'), uchar('\x8d'),
    uchar('\x95'), '/',  uchar('\xe5'), uchar('\xb7'), uchar('\xa5'), uchar('\xe5'), uchar('\x85'), uchar('\xb7'),
    uchar('\xe6'), uchar('\x9d'), uchar('\xa1'), '/',  uchar('\xe5'), uchar('\x81'), uchar('\x9c'), uchar('\xe9'),
    uchar('\x9d'), uchar('\xa0'), uchar('\xe9'), uchar('\x9d'), uchar('\xa2'), uchar('\xe6'), uchar('\x9d'), uchar('\xbf'),
    '/',  uchar('\xe4'), uchar('\xb8'), uchar('\xad'), uchar('\xe5'), uchar('\xa4'), uchar('\xae'), uchar('\xe9'),
    uchar('\xa1'), uchar('\xb5'), uchar('\xe7'), uchar('\xad'), uchar('\xbe'), 0x64,  'n',  'a', 
    'm',  'e',  0x66,  'U',  'i',  'D',  'e',  'm', 
    'o',  0x67,  'v',  'e',  'r',  's',  'i',  'o', 
    'n',  0x65,  '1',  '.',  '0',  '.',  '0', 
    0xff, 
};
QT_MOC_EXPORT_PLUGIN(UiDemoPlugin, UiDemoPlugin)

QT_WARNING_POP
QT_END_MOC_NAMESPACE
