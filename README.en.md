# QES

**Qt 5.14.2 / C++11 · qmake · Windows (MSVC 2017) · MIT**

QES is a Qt5 desktop application framework built around a **cross-thread event bus**.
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
| Publish modes | Async broadcast, sync invoke, type/instance directed publish, request with timeout |
| Two backends | `CppEventBus` (worker thread, own driver) and `QtEventBus` (GUI event loop) |
| Plugin host | `QES::Plugin` + `QPluginLoader` + JSON metadata; dependency-ordered loading from `plugins/` |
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
| `DemoTest` | Business | Business plugin example | UiFramework, HighPerformanceNetworkPlugin |

`General/` holds base building-block plugins, `Business/` holds business plugins, and `TestPlugins/` is local-only (not tracked).
Dependencies are declared in each plugin's `*.json` and mirrored by `SUBDIRS` / `*.depends` in the `.pro` files.

## Build & run

```bat
:: x64 Native Tools Command Prompt for VS
set PATH=C://Qt//5.14.2//msvc2017_64//bin;%PATH%
qmake QES.pro
jom            :: or nmake
bin\win\debug\App.exe
```

`QES::Application` creates the bus and loads plugins from `plugins/` next to the executable.
`bin/config.ini` (used by `Launcher.exe`) selects `Mode`, `AppPath` and `WorkingDir`.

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
4. open a Pull Request describing motivation and verification.

## License

MIT, see [LICENSE](LICENSE). Copyright (c) 2026 xiyang.
