# QES：Qt5 跨线程事件总线 + 插件化桌面应用框架

`Qt 5.14.2` · `C++17` · `qmake` · `Windows (MSVC 2017+)` · `Linux (GCC / Clang)` · `MIT`

**一句话**：QES 以「事件名 + 参数签名」的 **跨线程事件总线（Event Bus）** 为内核，向上由 `QESCore` 宿主与一组 `General` 基础插件拼出完整的桌面应用外壳 —— 主窗口与区域管理、动作池、无边框窗口族与工具目录标题栏、QSS 换肤、设置中心、权限与登录、个人中心、日志 Dock，以及网络 / 串口业务插件。GUI 线程、工作线程和插件之间只共享事件契约，不必自己维护线程、队列和锁，也不必互相 include 头文件。

> 关键词 / Keywords：**Qt 事件总线**、**Event Bus**、发布订阅、Pub-Sub、**跨线程投递**、线程亲和性、**Qt 插件框架**、插件化、类注册表、**跨平台 Linux/Windows**、qmake
>
> `Qt event bus` · `publish-subscribe` · `cross-thread dispatch` · `thread affinity` · `Qt plugin framework` · `Linux Qt` · `class registry`

> 当前状态：**事件总线、插件化宿主、通用界面外壳、权限登录、个人中心与 Storage ORM 已完整可用；Windows 与 Linux 编译、插件加载与启动链路已打通**（GCC/Clang 宏合规、`.so` 扫描与 RPATH、`argc` 引用生命周期均已修复）。定向发布、插件反射与类反射仍在完善。

---

## 这个项目解决什么问题

多线程 Qt 程序里常见的三类麻烦，QES 各给了一套统一解法：

1. **工作线程要把结果送回界面**
   普通回调需要自己 `QMetaObject::invokeMethod` / 加锁 / 维护队列，还容易忘。QES 里订阅者创建在哪个线程，事件就在哪个线程执行；发布方只管 `postEvent`，跨线程投递由框架完成。
2. **模块之间、插件之间不想互相依赖**
   发布方和订阅方只共享「事件名 + 参数类型」，不 include 对方头文件。插件加载后自动接入同一条总线；同插件内部能拿到对象时可直接调用，只有跨插件解耦才走事件。
3. **同步等结果、超时、异常隔离**
   提供 `invokeEvent`（同步等到全部处理器）、`requestEvent`（带超时）；单个处理器抛异常不会打断其它订阅者，并计入运行统计。

**适合谁用**

- 用 Qt Widgets 做桌面端 / 工业上位机 / 设备管理软件，存在多线程与界面刷新；
- 已有 Qt 工程想加一层轻量事件总线，而不引入大型框架；
- 正在设计插件化宿主，需要跨 Windows / Linux 动态加载插件、按类名创建对象；
- 想参考一套可读的 C++17 事件总线与反射实现（核心库本身几乎不依赖 Qt）。

**不适合**：跨进程 / 分布式消息总线、网络消息中间件；单线程小项目直接用 signal/slot 通常更简单。

---

## 截图 / 演示

> 截图占位：把运行截图放到 `.screenshots/main.png`（或录屏 `.screenshots/demo.gif`），然后取消下面一行注释即可显示。
>
> 建议内容：主界面 + 控制台里的事件登记 / 插件加载日志。

<!-- ![QES 运行截图](.screenshots/main.png) -->

---

## 特性一览

| 能力 | 说明 |
|---|---|
| 事件路由 | 事件名 + 参数类型签名（`typeid` + `decay` 归一化），同名不同参互不干扰 |
| 跨线程 | 按订阅者线程亲和性：同线程就地调用，异线程投递到目标线程总线 |
| 发布方式 | 异步广播、同步调用、按类型定向、按实例定向、按插件作用域定向、带超时请求 |
| 返回值 | 统一封装为 `QES::AnyType`，支持 `get<T>()` / `getOr<T>()` |
| 双后端 | 工作线程用自带驱动线程的 `CppEventBus`；GUI 主线程用 `QtEventBus`（事件循环消费） |
| 运行统计 | `EventStatistic` 记录发布 / 派发 / 失败 / 丢弃次数与最大耗时 |
| 事件清单 | `BusEventRegistry` 汇总 `ON` / `PB` 登记，可自检同名事件签名是否对得上 |
| 插件化 | `QES::Plugin` + `QPluginLoader` + JSON 元数据，按 `depends` 依赖顺序加载 |
| 跨平台 | Windows `.dll` / Linux `.so` / macOS `.dylib` 自动识别；输出 RPATH、`-pthread`、头文件路径大小写与 GCC/Clang 成员函数取址均已适配 |
| 类注册 / 反射 | `REG(T)` 登记构造函数与类型特征；`ClassLoader` 可按类名创建对象，`Reflection` 查看类型与事件契约 |
| 模块线程归属 | `ServiceModule` / `GuiModule` 明确模块归属，服务线程池统一托管工作线程，避免插件各自乱建「虚假线程」 |
| 插件参数体系 | `QESRuntime.json` 按插件名存放配置；`Q_PROPERTY` / `QMetaProperty` 自动读写，复合类型走 `QES::ParamFormat<T>`，支持运行时回写 |
| 插件化界面外壳 | `UiFramework` 主窗口 + 区域管理器（`ManagerFactoryRegistry` 装配）+ `ActionPool`；`Frameless` 无边框窗口族；`ThemePlugin` QSS 换肤；`SettingsPlugin` 设置页注册 |
| 标题栏工具目录 | `TitleBar::addToolWidget(ToolWidgetDesc)` 挂载工具项，`addToolRoot(ToolRootDesc)` 扩展根节点；系统内置默认「游客」根节点，登录后显示用户名；根节点与右侧区控件共用同一右侧容器 |
| 权限体系 | `PermissionCore`：`PermissionRegistry` 声明用户/角色/权限点，`QES_PERMISSION_BIND` + `WidgetPermissionGuard` 按权限自动显隐控件，登录门禁与权限旁路 token，`PermissionBridge` 独立线程落库 |
| 插件化注册表 | `ManagerFactoryRegistry`（界面管理器工厂）、`SerialDataHandlerRegistry`（串口数据处理器）、`LogCategoryRegistry`（日志分类）、`PersonalFieldRegistry`（个人中心字段），插件扩展不再改宿主代码 |
| 数据存储 | `Storage` 库：`SqlStorageManager` + 查询构造器（Query/Insert/Update/DeleteBuilder）+ `Repository` / `Query` / `Entity` ORM，支持 SQLite / MySQL / PostgreSQL |
| 皮肤资源化 | 皮肤包编译进 qrc，启动时按 `RuntimeConfig::runtimeRoot()` 释放到 `<bin>/style`，QSS 支持热更新与新增皮肤热感知 |
| 无边框窗口 | Widget / Dialog / MessageBox 三类窗口、中文 `StandardButton`、标题栏绝对居中、系统按钮图标由两套 QSS 提供、原生白边修复 |

---

## 现在的 QES：从内核到应用外壳

早期版本的 QES 只是一个事件总线内核；现在它已经长成一套**可运行的跨平台桌面应用骨架**：

| 层 | 位置 | 职责 |
|---|---|---|
| 内核层 | `src/Libs/QESCore/` | 事件总线、路由、订阅者、发布器、插件加载/管理、类注册与反射、`RuntimeConfig`、`Application`、`QssFileMonitor` |
| 支撑库 | `src/Libs/HighPerformanceNetwork/`、`TinyLog/`、`Storage/`、`PermissionCore/` | 网络传输实现、日志库、SQL/ORM 存储、权限注册/判定/守卫与权限桥（按插件需要链接） |
| 宿主层 | `src/Apps/App/`、`src/Apps/Launcher/` | `QES::Application` 建总线 + 加载插件；Launcher 读 `config.ini` 指定 `AppPath` / `WorkingDir`（**仅 Windows**） |
| 基础插件层 | `src/Plugins/General/` | 每个插件都是一块「基础构建件」，拼出界面外壳与通用能力 |
| 业务插件层 | `src/Plugins/Business/` | 具体业务，通过事件与设置页接入，不反向依赖基础插件的实现细节 |

`General` 下的所有插件都是**基础构建插件**，`Business` 下的是**业务插件**；`TestPlugins/` 仅本地测试，不入库、不参与构建。插件之间的依赖写在各自 `*.json` 的 `depends` 中（值是 JSON `name`，不是文件名），`General.pro` / `Plugins.pro` 的 `SUBDIRS` 与 `*.depends` 必须与之保持一致。

---

## 插件一览（当前 10 个）

| 插件 | 分类 | 职责 | 依赖 | 对外 API / 关键运行参数 |
|---|---|---|---|---|
| `UiFramework` | General | 主窗口与区域管理：菜单 / 工具条 / 中央区 / Dock / 状态栏 / 窗口 / 托盘；`ManagerFactoryRegistry` 工厂注册与装配；`ActionPool` 动作注册与查找 | — | `api/AppWindow.h`、`UiManager`、`ManagerFactoryRegistry`、`ActionPool`、`AppWindowListener`；`title`、`showMode`、`trayEnabled`、`statusMessage` |
| `Frameless` | General | 无边框窗口体系：拖拽移动、8 向缩放、菜单栏融合标题栏、Aero Snap、原生白边修复；`TitleBar` 工具目录（`addToolWidget` / `addToolRoot`） | UiFramework | `api/FramelessWidget.h` / `FramelessDialog.h` / `FramelessMessageBox.h` / `TitleBar.h`；`titleBarHeight`、`resizeBorder`、`defaultResizable` |
| `ThemePlugin` | General | QSS 换肤：标题栏下拉切换皮肤、新增皮肤热感知、皮肤资源运行时释放 | UiFramework, Frameless | `style/<皮肤id>/` 皮肤包；`defaultStyle`、`buttonToolTip`、`showNoneEntry` |
| `SettingsPlugin` | General | 标题栏设置按钮 + `QTabWidget` 设置对话框，插件可注册自己的设置页 | UiFramework, Frameless | `api/SettingsPage.h`；`dialogTitle`、`dialogSize`、`paramsPageEnabled`、`generalPageEnabled` |
| `PermissionPlugin` | General | 登录认证与首屏门禁、用户 / 角色 / 权限点管理（弹窗以权限管理为父节点、四个子页面为树形导航）、权限旁路开关、标题栏「权限管理」入口按子权限任一可用显隐 | UiFramework, Frameless | `api/IPermissionWidgets.h`；`gateMainWindow`、`showLoginOnStart`、`seedOnStart`；核心在 `src/Libs/PermissionCore/` |
| `PersonalCenterPlugin` | General | 工具目录首位入口「个人中心」，按权限绑定仅在登录后可见；查看并修改当前登录用户信息，字段可扩展 | UiFramework, Frameless | `api/PersonalFieldRegistry.h`；无必填参数 |
| `LogPlugin` | General | 日志输出与界面 Dock 展示；`LogCategoryRegistry` 支持插件注册日志分类 | UiFramework | `api/LogCategoryRegistry.h`；`dockArea`、`dockId`、`dockTitle`、`dockOrder` |
| `MultiplexSerialPort` | General | 多路串口通道管理；`SerialDataHandlerRegistry` 让插件按名称注册数据处理器，桥接转发 `post_dataReceived` | — | `api/SerialDataHandlerRegistry.h`；`LowerPCSerailConfig.json`；`autoStart`、`configPath` |
| `HighPerformanceNetworkPlugin` | General | UDP / TCP / HTTP 高性能通信，对上提供 `PB` / `ON` 事件接口与网络设置页 | SettingsPlugin, UiFramework | `params` 下按实例名配置 transport；`settingsPageEnabled`、`settingsPageTitle`、`autoRestore` |
| `DemoTest` | Business | 业务插件示例 | PermissionPlugin | — |

> 仓库内 `General` 共 9 个、`Business` 1 个；运行时 `QESRuntime.json` 可通过 `enable: false` 关闭某个插件（默认示例配置关闭了 `LogPlugin`）。

### 界面外壳的几个要点

- **动作解耦**：没有中枢式 `ActionManager`，改为 `ActionPool` 登记 `ActionDesc`，由 `UiManager::action()` / `AppWindow::findAction()` 查找；`ActionDesc::handler` 同时支持普通函数、lambda 与成员函数指针（如 `d.handler = &TrayManager::onShowWindow;`）。
- **管理器工厂**：`UiFramework` 内置的 window / central / dock / statusbar / menu / toolbar / tray 管理器统一通过 `ManagerFactoryRegistry::registerFactory` + `createAll` 装配；`FramelessManager` 同样以工厂方式注册，卸载时按 `owner` 撤回。
- **标题栏工具目录**：`TitleBar::addToolWidget(ToolWidgetDesc)` 是工具项的唯一挂载入口，按 `rootId` 进入对应根节点目录，支持 `id` 幂等替换、`order` 排序与 `insertFirst` 置顶；`TitleBar::addToolRoot(ToolRootDesc)` 可更新默认根节点或扩展新的根节点。默认根节点由 Frameless 自带（QSS 头像图标，默认标题「游客」，登录后由 `PermissionPlugin` 同步为用户名）。工具按钮与 `addRightWidget` 控件同处一个右侧区容器，根节点按钮按 `order` 排在右侧区尾部紧邻系统按钮，`removeByOwner` 按 `owner` 级联回收。
- **标题栏**：`TitleBar` 把标题脱离布局流，按标题栏水平中点定位到不与左右控件重叠的安全矩形，任意一侧增删 widget 都不会挤占标题；文本过长自动省略。
- **权限驱动显隐**：`QES_PERMISSION_BIND(button, key, name, type, parentKey, desc)` 注册权限点并在 `PermissionBridge` 线程校验后写 `qesPermissionAllowed` 动态属性，`WidgetPermissionGuard` 据此自动 `setVisible`；未登录或未激活时按 fail-closed 处理，父权限经父链继承可授予全部子权限。
- **无边框窗口**：三类窗口各自独立成文件，`FramelessMessageBox` 覆盖了 18 个 `QMessageBox::StandardButton` 的中文文案；Windows 原生事件层处理 `WM_NCHITTEST` / `WM_NCCALCSIZE` / `WM_NCACTIVATE` 并配合 DWM 去掉白边；模态弹窗的失焦提示闪烁保留，闪烁帧改红、结束后恢复主题原色。
- **事件注册去重**：`ON` 宏的静态注册器会在多个动态库各实例化一次，`FuncRegistry::add` 在框架层按 `(routeId, classKey, 事件名)` 去重，避免 `plugindLoaded` 之类事件被重复调用。

### 皮肤包与 QSS 资源

一个皮肤 = 一个目录，三部分自齐：

```
<bin>/style/<皮肤id>/
    <皮肤id>.json     描述信息（中文名、说明、指定样式文件）
    qss/*.css         样式文件
    image/*.png       该皮肤自己的图标资源
```

内置两套：**暗夜蓝 `black`**、**晴空白 `light`**。皮肤包通过 `style/style.qrc` 编进 `ThemePlugin`，启动时由 `ThemeListener` 释放到 `RuntimeConfig::runtimeRoot()/style`，因此 Launcher 指定任意 workspace 首屏也有皮肤。每套皮肤提供 14 个 PNG 图标（共 28 个）：系统按钮（最小化 / 最大化 / 还原 / 关闭）、工具目录根节点头像、个人中心 / 权限管理 / 设置 / 换肤按钮，以及 checkbox / radio / 下拉箭头，全部由 QSS 的 `qproperty-icon` 注入，代码不绘制图标。

> **注意**：QSS 由 `qApp->setStyleSheet(QString)` 从字符串加载，Qt 把 `url()` 相对**进程工作目录**解析，而不是相对样式文件所在目录。`QES::Application` 启动时已调用 `QDir::setCurrent(RuntimeConfig::runtimeRoot())` 把工作目录统一切到 `<bin>/`（可执行文件与库仍留在 `bin/<os>/<mode>/`），因此样式里统一写 `url(./style/<皮肤id>/image/xxx.png)`；写成 `url(../image/xxx.png)` 会解析到不存在的目录并被静默忽略。自定义宿主需自行切换到 `<bin>`，或改用绝对 `url()`。

---

## 插件参数与运行配置

`bin/QESRuntime.json` 是启动配置（属于运行产物，不入库），`ui` 控制是否启用界面，`plugins` 下按**插件名**存放参数：

```json
{
  "ui": true,
  "plugins": {
    "UiFramework": { "enable": true, "title": "QES-ES", "showMode": "auto" },
    "ThemePlugin": { "enable": true, "defaultStyle": "black" },
    "HighPerformanceNetworkPlugin": {
      "enable": true,
      "params": {
        "UDP1": { "transportType": "UDP", "localAddress": "127.0.0.1", "localPort": 1001 }
      }
    }
  }
}
```

- `enable: false` 的插件不加载（默认示例配置禁用 `LogPlugin`）；依赖被禁用的插件会一并跳过；
- 顶层 `database` 节点配置数据库（`driver` / `host` / `port` / `database` / `username` / `password` / `options`），供 `Storage` 与权限数据落库使用；
- 顶层 `permissionBypassToken` 填写与数据库一致的解锁串时，本次启动跳过权限加载与首屏登录门禁，便于本地调试；
- 插件继承 `QObject`，参数通过 `metaObject()` / `Q_PROPERTY` 自动读写，新增参数不用改框架；
- 复合类型（如网络 transport 列表、以对象 `name` 为 key 的配置）用 `QES::ParamFormat<T>` 定制序列化；
- `RuntimeConfig` 提供 `ensurePluginArgs` / `applyPluginArgs` / `collectPluginArgs` / `savePluginArgs`，支持启动时读取与运行时回写；
- `SettingsPlugin` 的参数页直接展示这些参数，改完即回写配置。

---

## 快速开始 Quick Start

### 0. 环境要求

| 平台 | 编译器 / Qt | 说明 |
|---|---|---|
| Windows | Qt 5.14.2 + MSVC 2017 及以上（x64） | 源码含中文注释，MSVC 由公共配置强制 `/utf-8 /MP` |
| Linux | Qt 5.14.2 / 5.15 + GCC / Clang（C++17） | 需 `build-essential`、`qtbase5-dev`、`qtbase5-dev-tools`、`qt5-qmake` |
| macOS | Qt 5.14.2 / 5.15 + Clang | 插件后缀自动识别 `.dylib`，界面相关原生事件按平台条件编译 |

- 构建系统为 **qmake**（不是 CMake），公共配置在 `global.pri` 与 `features/*.prf`；
- 全项目锁定 **C++17**（`features/common_base.prf`）。

### 1. 获取代码

```bash
git clone https://gitee.com/yqxiyang/qes.git
cd qes
```

GitHub 镜像：`git clone https://github.com/yqxiyang/QES.git`

### 2. 构建（Windows）

**方式 A：Qt Creator（推荐）**

1. 打开顶层 `QES.pro`；
2. 选择 `Desktop Qt 5.14.2 MSVC2017 64bit` 套件；
3. 构建 `src` 子项目（会按依赖编译 `Libs` → `Plugins` → `Apps`，其中 `Launcher` 仅在 `win32` 下加入构建）。

**方式 B：命令行**

```bat
:: 在“x64 Native Tools Command Prompt for VS”里执行
set PATH=C:\Qt\5.14.2\msvc2017_64\bin;%PATH%
cd /d D:\path\to\qes
qmake QES.pro
jom
:: 没有 jom 就用 nmake
```

产物位置：

```
bin\win\debug\App.exe
bin\win\debug\QESCore.dll
bin\win\debug\plugins\*.dll
```

### 3. 构建（Linux）

```bash
sudo apt install build-essential qtbase5-dev qtbase5-dev-tools qt5-qmake
qmake QES.pro
make -j$(nproc)
```

产物位置：

```
bin/linux/debug/App
bin/linux/debug/libQESCore.so
bin/linux/debug/plugins/*.so
```

也可以使用 Qt 官方安装包里的 `qmake`（Qt 5.14.2 / 5.15 均可）。`features/common_base.prf` 已为 unix 目标写入 `QMAKE_RPATHDIR`（`bin/linux/<mode>` 与 `plugins/`）和 `-pthread`，`PluginManager` 自动扫描 `*.so`，因此构建完成后可直接运行，无需手工设置 `LD_LIBRARY_PATH`。

### 4. 运行

```bash
# Linux
./bin/linux/debug/App
```

```bat
:: Windows
bin\win\debug\App.exe
```

Windows 还可使用可选的启动器（已纳入 `win32` 主构建，产物 `bin\Launcher.exe`）：

```bat
bin\Launcher.exe
```

`bin\config.ini` 决定启动哪个程序：

```ini
[Run]
Mode=debug
; AppPath 缺省为 bin\win\<Mode>\App.exe
; WorkingDir 缺省为 bin 目录
```

`QES::Application` 会从 **可执行文件所在目录** 下的 `plugins/` 加载插件，所以「构建产物放在一起」即可直接运行。启动后控制台会输出 QES 日志、插件加载结果，以及 `BusEventRegistry::logSummary()` 打印的事件登记清单；插件被接受时会看到 `load success: ...`。

### 5. 最小接入示例

把 `QESCore` 的头文件加入包含路径并链接 `QESCore` 后（仓库里的 `features/*.prf` 已封装这些配置）：

```cpp
#include <QESCore/Module.h>
#include <QESCore/MethodRegistry.h>
#include <QDebug>

// Module = Publisher + Subscriber
class Calculator : public QES::Module
{
public:
    QES_CLASS(Calculator);          // 使用 PB/ON 的类必须声明自身类型（GCC/Clang 合规）

    int add(int a, int b) { return a + b; }

    ON(add, Calculator::add)        // 订阅 "add" 事件
};

void demo()
{
    Calculator calc;

    QES::AnyType r = calc.invokeEvent("add", 1, 2);  // 同步，等所有处理器
    qDebug() << r.getOr<int>(0);                     // 3

    calc.postEvent("add", 3, 4);                     // 异步广播，丢弃返回值
}
```

---

## 架构总览

框架里没有「全局唯一」的事件循环，而是 **每个线程一个总线**：总线负责本线程的订阅者登记，并把任务送回本线程执行；`EventBusManager` 在派发时负责跨线程转发。这是整套机制的核心。

```
                    Publisher（发布侧，任意线程）
             postEvent / invokeEvent / postTo / requestEvent
                              │
                              ▼
                    WorkVisitorEvent<Args...>
                 RouteKey = 事件名 + 参数类型签名(typeid)
                              │
                              ▼
        ┌───────── EventBusManager::dispatchEvent / requestEvent ─────────┐
        │                                                                 │
        │  FuncRegistry::find(key) ──► 该签名下的全部处理器               │
        │                                                                 │
        │  ① 静态 / 全局处理器：无对象归属 → 调用线程就地执行一次          │
        │                                                                 │
        │  ② 成员处理器：遍历 allSubscribers()（所有线程总线上的订阅者）   │
        │        ├─ SubscriberFilter / pluginScope 过滤（定向发布用）      │
        │        ├─ accepts(sub)：handler 所属类能否绑定该订阅者            │
        │        └─ affinity() == 当前线程 ?                               │
        │               ├─ 是 → 就地调用（绝不自等）                       │
        │               └─ 否 → sub->bus()->post(λ)                       │
        └───────────────────────────────┬─────────────────────────────────┘
                                        │
                   ┌────────────────────┴────────────────────┐
                   ▼                                         ▼
          CppEventBus（工作线程）                     QtEventBus（GUI 主线程）
     deque 队列 + mutex/条件变量                  deque 队列 + invokeMethod(Queued)
     + 自带驱动线程 exec()                       由 GUI 事件循环消费
```

**设计要点**

- 订阅者从「所有线程的总线」里收集，只查当前线程会漏掉跨线程订阅者；
- 分派前先看订阅者亲和性，同线程就地产出结果，跨线程才进队列；
- 事件对象用 `shared_ptr` 共享所有权，跨线程任务各自持有一份，执行完自动释放；
- 任务出队后还会用 `containsSubObject` 复核一次，避免订阅者已析构导致的悬空；
- 单个处理器抛异常会被捕获并记录，不影响其余订阅者，同时写入 `EventStatistic`。

---

## 事件路由：事件名 + 参数签名

`RouteKey` 由两部分组成，同名但参数不同的订阅互不干扰：

| 组成 | 示例 | 来源 |
|---|---|---|
| 事件名 | `"add"` | 订阅 / 发布时传入 |
| 参数签名 | `typeid(std::tuple<int,int>).name()` | 登记侧 `FunctionTraits::ArgsTuple`，发布侧 `decay<Args>...` |

两侧都会先经过 `DecayTuple` 归一化，因此 handler 写成 `const std::string&` 而发布传 `std::string` 也能命中。

---

## 两种总线后端

| | `CppEventBus` | `QtEventBus` |
|---|---|---|
| 适用线程 | 普通工作线程 | Qt GUI 主线程 |
| 队列 | `std::deque<Task>` + `mutex` + `condition_variable` | `std::deque<Task>` + `mutex` |
| 谁消费 | 总线自带驱动线程，`exec()` 阻塞取任务（Linux 下使用 pthread） | 所属 Qt 线程的事件循环：`post()` 用 `QMetaObject::invokeMethod(Qt::QueuedConnection)` 投递一次消费任务 |
| 带来什么 | 使用方完全不用写线程 / 循环 | 界面订阅始终在 GUI 线程执行，可安全碰控件 |
| 生命周期 | 构造即启动，析构 `quit + closeWait` | 随 Qt 对象树销毁 |

选择逻辑在 `EventBusManager::getEventBus()`：
`isManualDriveThread(threadId)` 为真走 Qt 后端，否则走 C++ 后端。

主线程必须被标记为手动驱动，`QES::Application` 已在加载插件前调用
`setManualDriveThread`；自定义宿主需要自己补这一步，且必须在任何订阅者创建之前调用。

> 说明：`QtEventBus` 里原有的 `QTimer` 周期泵当前在源码中是被注释掉的，任务目前依赖 `invokeMethod` 投递到 GUI 事件循环。因此 **主线程必须正在跑 `QApplication::exec()`**，否则跨线程投递给界面订阅者的任务不会执行。

---

## 发布与请求接口

| 接口 | 语义 | 返回值 | 阻塞 |
|---|---|---|---|
| `postEvent(name, args...)` | 异步广播 | 丢弃 | 否 |
| `invokeEvent(name, args...)` | 同步，等所有处理器（含跨线程） | 第一个非空结果 | 是（无超时） |
| `postTo<Target>(name, args...)` | 定向：只发给能 `dynamic_cast` 到 `Target` 的订阅者 | 丢弃 | 否 |
| `postTo(instance, name, args...)` | 定向：只发给指定订阅者 | 丢弃 | 否 |
| `postToPlugin(pluginName, name, args...)` | 定向：只发给指定插件作用域的实例订阅者 | 丢弃 | 否 |
| `postToOwnScope(name, args...)` | 定向：只发给同插件作用域的实例订阅者 | 丢弃 | 否 |
| `requestEvent(name, timeout, args...)` | 同步 + 超时 | 第一个非空结果 | 最多等 `timeout` |

**返回值聚合规则**：同线程结果优先，其次取跨线程收集到的第一个非空值。

**requestEvent 的跨线程同步**：用一个共享的 `RequestSync`（mutex + condition_variable + pending 计数）。
同线程订阅者永远走就地调用分支，`pending` 保持 0，`wait()` 立即返回 —— 所以 **请求接口不会等自己**。

**运行时订阅（不依赖 `ON` 宏）**：

```cpp
QES::HandlerBase* h = QES::subscribe("add", &Calculator::add);
QES::unsubscribe("add", h);
```

---

## 订阅者生命周期

```cpp
Subscriber::Subscriber() : m_bus(EventBusManager::getCurrentEventBus()) { m_bus->addSubObject(this); }
Subscriber::~Subscriber() { forEachEventBus(... removeSubObject(this) ...); }
```

- 构造时登记到**当前线程**的总线（不存在则自动创建并驱动）；
- `affinity()` 返回总线的执行线程，派发时据此决定就地还是投递；
- 析构时从所有总线摘除，避免残留失效指针；
- `EventBusThreadScope` 可在线程入口做「创建 → 使用 → 注销」的 RAII 配对。

---

## 代码示例

### 订阅

```cpp
class Test : public QObject, public QES::Module   // Module = Publisher + Subscriber
{
    Q_OBJECT
public:
    QES_CLASS(Test);                              // 使用 ON/PB 必须声明
    int add(int a, int b);

    ON(add, add)      // 宏内部取 &QesSelfClass::add；写在类体内即可
};
```

`ON` 同时生成内省类型 `Test::QesSubscribe_add`（`event()` 返回事件名），
并把「某类订阅了某事件」登记进 `BusEventRegistry`，形成可查询的事件清单（类名 / 事件名 / 参数签名 / 文件:行）。

> **跨平台要点**：GCC / Clang 按 ISO C++ 要求取非静态成员函数地址时必须显式限定为 `&Class::method`，MSVC 则允许未限定写法。因此在每个使用 `PB` / `ON` 的类体开头写一次 `QES_CLASS(ClassName)`，宏内部统一使用 `&QesSelfClass::...`，Windows / Linux / macOS 三端均合规。也可以用 `ON(eventName, ClassName::method)` 显式写出类名。

### 发布

```cpp
QES::Module module;

module.postEvent("add", 1, 2);                     // 异步广播
QES::AnyType r = module.invokeEvent("add", 1, 2);  // 同步等待
module.postTo<Test>("add", 1, 2);                  // 定向到类型
module.postTo(obj, "add", 1, 2);                   // 定向到实例
module.requestEvent("add", std::chrono::milliseconds(500), 1, 2); // 带超时
```

### 强类型接口宏

```cpp
PB(dataChanged, int, int)   // 生成 post_dataChanged(int,int) / invoke_dataChanged(int,int)
```

### 类注册（反射雏形）

```cpp
// MyClass.cpp —— 只写在实现文件，放头文件会重复定义
REG(MyClass)
```

注册信息汇总为 `fwdetail::Entry{name, create, key, file, line, size, ...}`，通过 `IPlugin::classInfo()` 交给宿主，
`ClassLoader::create<T>("MyClass")` 可按类名创建实例。

### 写一个插件

```cpp
// MyPlugin.h
#include <QESCore/Plugin.h>

class MyPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "MyPlugin.json")
public:
    MyPlugin() = default;

protected:
    void init() override;   // start() 内部调用 init()，期间自动设置插件作用域
};
```

```json
{
    "name": "MyPlugin",
    "depends": ["UiFramework"]
}
```

- 插件工程通过 `src/Plugins/Plugins.pro` 生成的 `.qmake.conf`（`CONFIG += plugin_build`）自动输出到 `bin/<os>/<mode>/plugins`；
- 新增插件目录后要加入 `Plugins.pro` 的 `SUBDIRS`，否则不会被构建；
- `depends` 写依赖插件 JSON 中的 **`name`**（如 `["UiFramework"]`，不是 `UiFramework.dll` / `libUiFramework.so`），`PluginManager` 按 `name -> 路径` 预扫描映射递归先加载依赖，并检测循环依赖；依赖被 `QESRuntime.json` 禁用时依赖方一并跳过；
- 宿主启动时按平台扫描 `*.dll` / `*.so` / `*.dylib`，加载失败会捕获 `PluginException` 并继续加载其它插件；
- Linux 下插件与库的输出目录已写入 `QMAKE_RPATHDIR`，无需手工配置动态库搜索路径。

---

## 目录结构

```
QES/
├── QES.pro                  顶层 subdirs 工程
├── global.pri               全局路径（bin / lib / include 根目录、按 OS 分子目录）
├── .qmake.conf              qmake 时由 QES.pro / Plugins.pro 自动生成
├── features/
│   ├── common_base.prf      公共配置：C++17、输出目录、头文件拷贝、-lQESCore、
│   │                        MSVC /utf-8 /MP、unix RPATH 与 -pthread
│   ├── comm_build.prf       应用程序配置
│   └── plugin_build.prf     插件配置（输出到 plugins 子目录）
├── src/
│   ├── src.pro
│   ├── Libs/
│   │   ├── QESCore/                    核心库
│   │   │   ├── eventbus/               总线、路由、订阅者、发布器、事件统计
│   │   │   ├── Reflection/             进程级类型反射
│   │   │   ├── Application.*           Qt 应用宿主（建总线 + 加载插件）
│   │   │   ├── Plugin.*                IPlugin / Plugin 基类
│   │   │   ├── PluginLoader.*          QPluginLoader 封装、JSON 元数据、类加载器
│   │   │   ├── PluginManager.*         插件目录扫描与依赖加载（跨平台后缀）
│   │   │   ├── ClassRegistry.*         插件级类注册表与 REG 宏
│   │   │   ├── RuntimeConfig.*         运行根目录、启动配置与插件参数
│   │   │   ├── QssFileMonitor.*        皮肤目录扫描与 QSS 热更新
│   │   │   └── ParamFormat.*           复合参数序列化
│   │   ├── HighPerformanceNetwork/     网络传输实现
│   │   ├── TinyLog/                    日志库
│   │   ├── Storage/                    SQL / ORM 存储（builder / orm / dialects / core）
│   │   └── PermissionCore/             权限核心（PermissionRegistry / PermissionManager / 守卫 / PermissionBridge）
│   ├── Apps/App/                        最小宿主示例（QES::Application）
│   ├── Apps/Launcher/                   Windows 启动器（读 config.ini，仅 win32 构建）
│   └── Plugins/                         插件工程
│       ├── General/                     基础构建插件（9 个，api/ 为对外头文件）
│       │   ├── UiFramework/             主窗口、区域管理器工厂与 ActionPool
│       │   ├── Frameless/               无边框窗口族与 TitleBar 工具目录
│       │   ├── ThemePlugin/             QSS 换肤 + style/ 皮肤包（qrc）
│       │   ├── SettingsPlugin/          设置对话框与设置页注册
│       │   ├── PermissionPlugin/        登录门禁、用户/角色/权限点管理与权限管理入口
│       │   ├── PersonalCenterPlugin/    个人中心入口与可扩展字段注册表
│       │   ├── LogPlugin/               日志 Dock 与日志分类注册表
│       │   ├── MultiplexSerialPort/     多路串口与串口数据处理器注册表
│       │   └── HighPerformanceNetworkPlugin/  UDP/TCP/HTTP 通信
│       ├── Business/DemoTest/           业务插件示例
│       └── TestPlugins/                 仅本地测试，不入库
├── bin/<os>/<mode>/         可执行文件、QESCore.dll / libQESCore.so、plugins/
├── bin/style/<皮肤id>/       运行时释放的皮肤包（由 qrc 生成，不入库）
├── bin/QESRuntime.json      启动配置与插件参数（运行产物，不入库）
├── lib/<os>/<mode>/         导入库、PDB 符号
├── include/Libs/QESCore/    构建时拷贝的公共头
├── .screenshots/            截图 / GIF
└── LICENSE                  MIT
```

其中 `<os>` 为 `win` 或 `linux`，`<mode>` 为 `debug` 或 `release`（由 `global.pri` 与两个 prf 决定）。

**运行工作目录**：qmake 只控制构建输出目录，不设置进程运行期 cwd。`QES::Application::initApplication()` 会把 cwd 统一切到 `RuntimeConfig::runtimeRoot()`（即 `<bin>`），因此无论从 Qt Creator、终端还是 Launcher 启动，QSS `url(./style/...)`、`bin/QESRuntime.json`、串口默认配置等共享资源都相对同一目录解析；可执行文件、动态库与插件仍位于 `bin/<os>/<mode>/`。

---

## 构建说明与本地路径配置

### 工程约定

- Qt 5.14.2（Linux 亦支持 5.15），qmake，**C++17**（`features/common_base.prf` 统一设置）；
- MSVC 全局 `/utf-8 /MP`：源码含中文注释，缺了会先报 C4819 再引发语法错；
- 除 `QESCore` 外所有目标自动链接 `-lQESCore`，不需要手写 `LIBS`；
- 构建时会把公共头拷贝到 `include/<相对 src 的路径>`，例如 `include/Libs/QESCore/`；
- `INC_HEADERS` 声明库对外导出的头文件，`api/` 声明插件对外导出的头文件；
- Linux 下 unix 目标统一追加 `-pthread` 与输出目录 RPATH，头文件包含路径已统一为 `include/Libs` 大小写。

### 本机配置（无需改动的默认项）

- **输出根目录**：由 `global.pri` 的 `G_BIN_ROOT` / `G_LIB_ROOT` / `G_INC_ROOT` 决定，默认就在仓库内；
- **`build_launcher.bat`**（仅 Windows 可选）：通过 `vswhere` 自动定位 `vcvars64.bat`，也可用环境变量 `VCVARS64` 指定；无需再硬编码 VS 与仓库路径；
- **`bin/config.ini`**（仅 Windows Launcher）：`Mode=debug|release` 决定拉起哪个版本，`AppPath` / `WorkingDir` 不写时按默认规则拼；
- **`src/Plugins/.qmake.conf`**：qmake 生成物，来自顶层 `QES.pro`，`.gitignore` 已忽略，不要手工提交；
- **`bin/` / `lib/` / `include/`**：均为生成物，不入库。

### 产物与运行目录

```
bin/win/debug/                  |  bin/linux/debug/
├── App.exe                     |  ├── App
├── QESCore.dll                 |  ├── libQESCore.so
├── Qt5*.dll                    |  └── plugins/*.so
└── plugins/*.dll               |
```

宿主按「可执行文件目录/plugins」找插件；Windows 扫 `*.dll`，Linux 扫 `*.so`，macOS 扫 `*.dylib`。把插件和主程序放在同一套目录结构下即可直接运行。

---

## Linux 平台兼容说明

Windows 与 Linux 共用同一套 qmake 工程与源码，Linux 链路已完成以下适配：

| 问题 | 处理方式 | 对应位置 |
|---|---|---|
| `Windows.h` 无条件包含 | 改为 `#ifdef Q_OS_WIN` 条件包含 | `src/Libs/QESCore/Application.cpp` |
| 插件扫描与依赖文件名硬编码 `*.dll` | 新增 `pluginFileFilters()` / `pluginFileName()`，按平台返回 `.dll` / `.so` / `.dylib` 与 `lib<Name>.so` | `src/Libs/QESCore/PluginManager.h/.cpp` |
| Linux 找不到 `libQESCore.so` 与插件间 `.so` | `QMAKE_RPATHDIR` 写入 `bin/linux/<mode>` 与 `plugins/`，`LIBS` 追加 `-L<bin>/plugins` | `features/common_base.prf` |
| `EventBus::Thread` 使用 pthread | unix 侧追加 `-pthread`（编译与链接） | `features/common_base.prf` |
| GCC / Clang 拒绝未限定的成员函数取址 | 新增 `QES_CLASS(ClassName)`，`PB` / `ON` 内部统一 `&QesSelfClass::...`，13 处使用点同步补齐 | `src/Libs/QESCore/eventbus/MethodRegistry.h/.cpp` |
| `QApplication` 的 `argc` 引用悬垂导致 xcb 启动崩溃 | `Application` 与 `initApplication` 按 `int &argc` 接收参数，与 Qt 的生命周期一致 | `src/Libs/QESCore/Application.h/.cpp` |
| 头文件目录大小写不一致 | `INCLUDEPATH` 统一使用 `include/Libs` 与 `include/Libs/QESCore` | `features/common_base.prf` |
| Windows 专属 Launcher 参与 unix 构建 | `Apps.pro` 仅在 `win32` 下加入 `Launcher` | `src/Apps/Apps.pro` |
| Benchmark 插件 `.so` 同步 | unix 侧补 `cp -f` 复制到 `benchmark-plugins` | `src/Apps/CoreBenchmarkPlugin/CoreBenchmarkPlugin.pro` |

Linux 下排查插件加载失败的常用手段：`ldd bin/linux/debug/plugins/libXxx.so` 检查动态库依赖，`QT_DEBUG_PLUGINS=1 ./bin/linux/debug/App` 查看 Qt 插件加载细节。

---

## 已知限制

- `invokeEvent` 无超时，跨线程目标线程不驱动队列时会一直等待，线上代码建议用 `requestEvent`；
- 跨线程处理器要求目标线程正在驱动自己的队列：工作线程的 `CppEventBus` 自带驱动线程；手动驱动线程（如 Qt 主线程）必须有事件循环 / 周期调用 `processEvents()`；
- 主线程 `setManualDriveThread` 必须在任何订阅者创建之前调用；
- `QtEventBus` 的 `QTimer` 周期泵当前被注释，只依赖 `invokeMethod(Qt::QueuedConnection)`；
- `REG` 只能写在 `.cpp`，放头文件会因多次包含产生重复定义；
- 使用 `PB` / `ON` 的类必须写 `QES_CLASS(ClassName)`（或在 `ON` 中显式限定 `ClassName::method`），否则 GCC / Clang 会报 `ISO C++ forbids taking the address of a bound member function`；
- `Application` 的构造与 `initApplication` 必须以 `int &argc` 接收参数；自定义宿主若按值传递会造成 Qt 内部引用悬垂；
- `Launcher` 是纯 Win32 C 程序，仅在 Windows 构建和运行；Linux / macOS 直接启动 `App`；
- `bin/` 被 `.gitignore` 忽略：`QESRuntime.json` 与 `bin/style/` 都是运行产物，不入库；皮肤源文件在 `src/Plugins/General/ThemePlugin/style/`；
- `App/main.cpp` 不直接创建 `MainWindow`：主窗口由 `UiFramework` 插件的 `AppWindow` 构建，`Frameless` 提供无边框外壳，因此必须加载界面插件才能看到窗口；
- QSS 的 `url()` 相对**进程工作目录**解析，不是相对样式文件。`QES::Application` 已把 cwd 切到 `<bin>`，样式里写 `./style/<皮肤id>/image/...`；写 `../image/...` 会静默失效，自定义宿主若未切 cwd 需自行处理（详见「皮肤包与 QSS 资源」）；
- `.gitignore` 仅忽略 `src/Plugins/TestPlugins/`，新增正式插件放 `General` 或 `Business` 并同步 `.pro` 的 `SUBDIRS` 与 `depends`；
- 既有 `HighPerformanceNetworkPlugin` 的跨线程 socket 断言与退出阶段 timer 警告，以及 `QESCore` 定向发布/反射的后续演进，仍在持续处理中。

---

## Roadmap

- [x] 事件总线：事件名 + 参数签名路由、多播、同名不同参隔离
- [x] 跨线程：按订阅者亲和性自动就地执行或投递
- [x] 同步 / 异步 / 带超时请求，返回值贯通到 `AnyType`
- [x] 定向发布基础版：按接收者类型（含派生类）、指定实例、插件作用域过滤
- [x] 双后端：Qt 主线程走事件循环，普通线程走自带驱动线程
- [x] 插件加载（`QPluginLoader` + JSON 元数据）、依赖排序、类注册表与进程级反射索引
- [x] 事件运行统计（发布 / 派发 / 失败 / 丢弃 / 最大耗时）
- [x] 模块线程归属（ServiceModule / GuiModule）与统一服务线程池
- [x] 插件参数体系：Q_PROPERTY 自动读写、`ParamFormat` 复合类型、运行时回写
- [x] FuncRegistry 按 (routeId, classKey, 事件名) 去重，消除多 DLL 静态注册重复调用
- [x] 插件化界面外壳：UiFramework 区域管理器 + ActionPool（支持成员函数 handler）
- [x] 无边框窗口族、中文 StandardButton、标题栏绝对居中、QSS 图标体系
- [x] 标题栏工具目录：`addToolWidget` / `addToolRoot`、多根节点、默认「游客」根节点与登录用户名同步
- [x] 皮肤资源化（qrc → runtimeRoot/style）、QSS 热更新与模态闪烁提示
- [x] 权限体系：`PermissionRegistry` + `QES_PERMISSION_BIND` + `PermissionBridge` 后台线程、登录门禁与旁路 token
- [x] 个人中心：登录后可见、字段注册表可扩展
- [x] Storage 库：SQLite / MySQL / PostgreSQL 连接管理与 ORM `Repository` / `Query`
- [x] 插件化注册表：`ManagerFactoryRegistry`、`SerialDataHandlerRegistry`、`LogCategoryRegistry`、`PersonalFieldRegistry`
- [x] **Linux 平台兼容**：跨平台插件后缀与依赖解析、头文件路径大小写、RPATH / pthread、GCC/Clang 宏合规与 Qt `argc` 引用生命周期
- [ ] 定向发布完善：更细粒度 token 订阅、跨插件寻址策略
- [ ] 插件反射 / 类反射：属性与方法元信息导出、跨插件类查询
- [ ] 事件取消、优先级、背压策略
- [ ] `QtEventBus` 的可选 `QTimer` 泵与手动驱动策略
- [ ] 单元测试与更完整的示例工程

---

## 参与贡献

1. Fork 仓库并新建分支（如 `feat/xxx`）；
2. 遵循仓库根目录的 `.clang-format` / `.clang-tidy`；源码保持 UTF-8 无 BOM；
3. 不要提交 `bin/`、`lib/`、`include/`、`build*/`、`.qmake.conf` 等生成物；
4. 新增或修改 `QESCore` 公共接口时，同步更新本文档与 [Wiki](https://gitee.com/yqxiyang/qes/wikis)；
5. 提交 Pull Request，说明改动动机与验证方式（建议同时给出 Windows 与 Linux 的构建结果）。

问题与建议欢迎在 Gitee / GitHub 提 Issue。

---

## License

本项目采用 **MIT License**，详见 [LICENSE](LICENSE)。Copyright (c) 2026 xiyang。
