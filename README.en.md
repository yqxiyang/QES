# QES

**Qt 5.14.2 / C++17 · qmake · Windows (MSVC 2017+) · Linux (GCC / Clang) · MIT**

QES is a cross-platform Qt5 desktop application framework built around a **cross-thread event bus**.
GUI threads, worker threads and plugins communicate only through an *event name + argument signature*
contract, while a set of `General` base plugins assembles a complete application shell:
main window and region managers, action pool, frameless windows and tool-catalog title bar, QSS themes,
a settings center, login/permission management, personal center, a log dock, plus network / serial-port plugins.

> The full Chinese documentation lives in [README.md](README.md). This page is a short overview.

## Key features

| Capability | Notes |
|---|---|
| Event routing | Event name + parameter type signature; same name with different arguments never collides |
| Cross-thread dispatch | Dispatch by subscriber thread affinity: in-thread direct call, cross-thread enqueue |
| Publish modes | Async broadcast, sync invoke, type/instance/plugin-scope directed publish, request with timeout |
| Two backends | `CppEventBus` (worker thread, own pthread-backed driver) and `QtEventBus` (GUI event loop) |
| Plugin host | `QES::Plugin` + `QPluginLoader` + JSON metadata; dependency-ordered loading from `plugins/` |
| Cross-platform | Windows `.dll`, Linux `.so`, macOS `.dylib`; RPATH, `-pthread`, include-case and GCC/Clang compliance built in |
| Plugin arguments | `QESRuntime.json`; `Q_PROPERTY` / `QMetaProperty` auto read-write, `QES::ParamFormat<T>` for composites, runtime write-back |
| UI shell | `UiFramework` region managers (`ManagerFactoryRegistry`) + `ActionPool`; `Frameless` window family + `TitleBar` tool catalog (`addToolWidget` / `addToolRoot`); `ThemePlugin` QSS themes; `SettingsPlugin` page registry |
| Permission system | `PermissionCore`: `PermissionRegistry`, `QES_PERMISSION_BIND` + `WidgetPermissionGuard` auto visibility, login gate / bypass token, `PermissionBridge` background worker |
| Plugin registries | `ManagerFactoryRegistry`, `SerialDataHandlerRegistry`, `LogCategoryRegistry`, `PersonalFieldRegistry` |
| Storage | `Storage` SQL/ORM library (SQLite / MySQL / PostgreSQL, `Repository` / `Query` / builders) |
| Theme resources | Skin bundles compiled into qrc, released to `RuntimeConfig::runtimeRoot()/style` on startup, hot-reloadable QSS |
| Class registry | `REG(T)` + `ClassLoader` + `Reflection` |

## Plugins (10)

| Plugin | Category | Responsibility | Depends |
|---|---|---|---|
| `UiFramework` | General | Main window, region managers via `ManagerFactoryRegistry`, `ActionPool` | — |
| `Frameless` | General | Frameless Widget / Dialog / MessageBox, drag & 8-way resize, title bar with tool catalog | UiFramework |
| `ThemePlugin` | General | QSS skin switching, hot detection, runtime resource deployment (`black`, `light`) | UiFramework, Frameless |
| `SettingsPlugin` | General | Settings button + `QTabWidget` dialog, settings page registration | UiFramework, Frameless |
| `PermissionPlugin` | General | Login gate, user / role / permission-point management, admin entry visibility by sub-permission | UiFramework, Frameless |
| `PersonalCenterPlugin` | General | Personal center entry (login-gated), extensible field registry | UiFramework, Frameless |
| `LogPlugin` | General | Log output, dock panel and `LogCategoryRegistry` | UiFramework |
| `MultiplexSerialPort` | General | Multi-channel serial ports and `SerialDataHandlerRegistry` | — |
| `HighPerformanceNetworkPlugin` | General | UDP / TCP / HTTP transport, PB/ON event API, network settings page | SettingsPlugin, UiFramework |
| `DemoTest` | Business | Business plugin example | PermissionPlugin |

`General/` holds base building-block plugins, `Business/` holds business plugins, and `TestPlugins/` is local-only (not tracked).
Dependencies are declared in each plugin's `*.json` `depends` field using the JSON `name` (not file names), and mirrored by `SUBDIRS` / `*.depends` in the `.pro` files.

## Build & run

### Windows

```bat
:: x64 Native Tools Command Prompt for VS
set PATH=C:\Qt\5.14.2\msvc2017_64\bin;%PATH%
qmake QES.pro
jom            :: or nmake
bin\win\debug\App.exe
```

`bin\Launcher.exe` (optional, Win32 only) reads `bin\config.ini` to choose `Mode`, `AppPath` and `WorkingDir`.

### Linux

```bash
sudo apt install build-essential qtbase5-dev qtbase5-dev-tools qt5-qmake
qmake QES.pro
make -j$(nproc)
./bin/linux/debug/App
```

Output goes to `bin/linux/debug/` (`App`, `libQESCore.so`, `plugins/*.so`). The build sets `QMAKE_RPATHDIR`
and `-pthread`, and `PluginManager` scans `*.so`, so no manual `LD_LIBRARY_PATH` setup is needed.

`QES::Application` creates the bus and loads plugins from `plugins/` next to the executable.
Use `QT_DEBUG_PLUGINS=1` and `ldd` to diagnose plugin loading issues on Linux.

## Minimum example

```cpp
#include <QESCore/Module.h>
#include <QESCore/MethodRegistry.h>

class Calculator : public QES::Module          // Module = Publisher + Subscriber
{
public:
    QES_CLASS(Calculator)                       // required for PB/ON on GCC/Clang/MSVC
    PB(add, int, int)                           // generates post_add / invoke_add / call_add
    ON(calcDone, Calculator::onCalcDone)        // explicit class qualification
    void onCalcDone(int result) { /* handle result */ }
};

Calculator calc;
calc.post_add(1, 2);                            // strongly typed async publish
QES::AnyType r = calc.invokeEvent("add", 1, 2); // dynamic event name, sync wait
```

`QES_CLASS(ClassName)` declares `QesSelfClass` so `PB`/`ON` take `&QesSelfClass::method`,
which satisfies ISO C++ member-pointer rules on GCC/Clang as well as MSVC.

## Runtime configuration

`bin/QESRuntime.json` controls `ui` and per-plugin arguments (a runtime artifact, not tracked):

```json
{ "ui": true, "plugins": { "ThemePlugin": { "enable": true, "defaultStyle": "black" } } }
```

Themes live in `style/<skin>/` (`<skin>.json`, `qss/*.css`, `image/*.png`). Note that Qt resolves
QSS `url()` relative to the **process working directory** (`<bin>/`), not the stylesheet file,
so styles use `url(./style/<skin>/image/xxx.png)`.

## Contributing

1. Fork and create a feature branch; 2. follow `.clang-format` / `.clang-tidy`;
3. do not commit `bin/`, `lib/`, `include/`, `build*/`, `.qmake.conf`;
4. open a Pull Request describing motivation and verification (Windows and Linux builds are both welcome).

## License

MIT, see [LICENSE](LICENSE). Copyright (c) 2026 xiyang.
