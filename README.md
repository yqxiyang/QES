# QES：Qt5 / C++17 跨线程插件化事件总线（Event Bus）框架

`Qt 5.14.2` · `C++17` · `qmake` · `Windows / Linux` · `MIT`

**一句话**：QES 是一个基于 **Qt5 + C++17** 的 **跨线程事件总线（Event Bus）**，同时提供 **Qt 插件化加载**、**类注册表**与**类反射**能力。它让 GUI 线程、工作线程和插件之间以「事件名 + 参数签名」解耦通信，不必自己维护线程、队列和锁。

> 关键词 / Keywords：**Qt 事件总线**、**Event Bus**、发布订阅、Pub-Sub、**跨线程投递**、线程亲和性、**Qt 插件框架**、插件化、类注册表、类反射、C++17、qmake
>
> `Qt event bus` · `publish-subscribe` · `cross-thread dispatch` · `thread affinity` · `Qt plugin framework` · `class registry` · `reflection`

> 当前阶段：**事件循环 / 事件总线已完整可用**；定向发布、插件反射与类反射已有雏形，仍在完善。

---

## 这个项目解决什么问题

多线程 Qt 程序里常见的三类麻烦，QES 各给了一套统一解法：

1. **工作线程要把结果送回界面**
   普通回调需要自己 `QMetaObject::invokeMethod` / 加锁 / 维护队列，还容易忘。QES 里订阅者创建在哪个线程，事件就在哪个线程执行；发布方只管 `postEvent`，跨线程投递由框架完成。
2. **模块之间、插件之间不想互相依赖**
   发布方和订阅方只共享「事件名 + 参数类型」，不 include 对方头文件。插件加载后自动接入同一条总线。
3. **同步等结果、超时、异常隔离**
   提供 `invokeEvent`（同步等到全部处理器）、`requestEvent`（带超时）；单个处理器抛异常不会打断其它订阅者，并计入运行统计。

**适合谁用**

- 用 Qt Widgets 做桌面端 / 工业上位机 / 设备管理软件，存在多线程与界面刷新；
- 已有 Qt 工程想加一层轻量事件总线，而不引入大型框架；
- 正在设计插件化宿主，需要插件动态加载、按类名创建对象；
- 想参考一套可读的 C++11/17 事件总线与反射实现（核心库本身几乎不依赖 Qt）。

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
| 发布方式 | 异步广播、同步调用、按类型定向、按实例定向、带超时请求 |
| 返回值 | 统一封装为 `QES::AnyType`，支持 `get<T>()` / `getOr<T>()` |
| 双后端 | 工作线程用自带驱动线程的 `CppEventBus`；GUI 主线程用 `QtEventBus`（事件循环消费） |
| 运行统计 | `EventStatistic` 记录发布 / 派发 / 失败 / 丢弃次数与最大耗时 |
| 事件清单 | `BusEventRegistry` 汇总 `ON` / `PB` 登记，可自检同名事件签名是否对得上 |
| 插件化 | `QES::Plugin` + `QPluginLoader` + JSON 元数据，宿主扫描 `plugins/` 目录加载 |
| 类注册 / 反射 | `REG(T)` 登记构造函数与类型特征；`ClassLoader` 可按类名创建对象，`Reflection` 查看类型与事件契约 |

---

## 快速开始 Quick Start

### 0. 环境要求

- **Qt 5.14.2**（仓库产物与工程文件基于该版本；Qt 5.15 理论可用）
- **qmake**（不是 CMake）
- 支持 **C++17** 的编译器（Windows：MSVC 2017 及以上；Linux：GCC / Clang）
- Windows 额外需要 Visual Studio 的 C++ 工具链

### 1. 获取代码

```bash
git clone https://gitee.com/yqxiyang/qes.git
cd qes
```

GitHub 镜像：`git clone https://github.com/yqxiyang/QES.git`

### 2. 构建（Windows）

**方式 A：Qt Creator（推荐）**

1. 打开顶层 `QES.pro`；
2. 选择 `Desktop Qt 5.14.2 MSVC2017 32bit/64bit` 套件；
3. 构建 `src` 子项目（会按依赖编译 `Libs` → `Plugins` → `Apps`）。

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
./bin/linux/debug/App
```

也可以使用 Qt 官方安装包里的 `qmake`（Qt 5.14.2 / 5.15 均可）。

> Linux 注意：当前 `PluginManager` 只扫描 `*.dll`，且部分头文件路径按 Windows 大小写不敏感设计，插件加载与头文件查找需要你按「已知限制」自行调整。

### 4. 运行

```bat
bin\win\debug\App.exe
```

也可使用启动器（Windows，可选）。注意 `src/Apps/Apps.pro` 默认把 `Launcher` 注释掉了，
需要先取消注释（或用 `build_launcher.bat`）单独构建，产物才是 `bin\Launcher.exe`：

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

`QES::Application` 会从 **可执行文件所在目录** 下的 `plugins/` 加载插件，所以「构建产物放在一起」即可直接运行。

启动后控制台会输出 QES 日志、插件加载结果，以及 `BusEventRegistry::logSummary()` 打印的事件登记清单；插件被接受时会看到 `load success: ...`。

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
    int add(int a, int b) { return a + b; }

    ON(add, Calculator::add)   // 订阅 "add" 事件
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
        │        ├─ SubscriberFilter 过滤（定向发布用）                    │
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

两侧都会先经过 `DecayTuple` 归一化，因此 handler 写成 `const std::string&`
而发布传 `std::string` 也能命中。

---

## 两种总线后端

| | `CppEventBus` | `QtEventBus` |
|---|---|---|
| 适用线程 | 普通工作线程 | Qt GUI 主线程 |
| 队列 | `std::deque<Task>` + `mutex` + `condition_variable` | `std::deque<Task>` + `mutex` |
| 谁消费 | 总线自带驱动线程，`exec()` 阻塞取任务 | 所属 Qt 线程的事件循环：`post()` 用 `QMetaObject::invokeMethod(Qt::QueuedConnection)` 投递一次消费任务 |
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
    int add(int a, int b);

    ON(add, add)      // 宏内部取 &add；写在类体内即可
};
```

`ON` 同时生成内省类型 `Test::QesSubscribe_add`（`event()` 返回事件名），
并把「某类订阅了某事件」登记进 `BusEventRegistry`，形成可查询的事件清单（类名 / 事件名 / 参数签名 / 文件:行）。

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
    void init() override;   // start() 内部调用 init()
};
```

```json
{
    "depends": []
}
```

- 插件工程通过 `src/Plugins/Plugins.pro` 生成的 `.qmake.conf`（`CONFIG += plugin_build`）自动输出到 `bin/<os>/<mode>/plugins`；
- 新增插件目录后要加入 `Plugins.pro` 的 `SUBDIRS`，否则不会被构建；
- `depends` 写依赖插件的文件名（如 `["BasePlugin.dll"]`），`PluginManager` 会先加载依赖；
- 宿主启动时扫描“可执行文件目录/plugins”下的 `*.dll`，加载失败会捕获 `PluginException` 并继续加载其它插件。

---

## 目录结构

```
QES/
├── QES.pro                  顶层 subdirs 工程
├── global.pri               全局路径（bin / lib / include 根目录）
├── .qmake.conf              qmake 时由 QES.pro / Plugins.pro 自动生成
├── features/
│   ├── common_base.prf      公共配置：输出目录、头文件拷贝、-lQESCore、MSVC /utf-8
│   ├── comm_build.prf       应用程序配置
│   └── plugin_build.prf     插件配置（输出到 plugins 子目录）
├── src/
│   ├── src.pro
│   ├── Libs/QESCore/        核心库
│   │   ├── eventbus/        总线、路由、订阅者、发布器、事件统计
│   │   ├── Reflection/      进程级类型反射
│   │   ├── Application.*    Qt 应用宿主（建总线 + 加载插件）
│   │   ├── Plugin.*         IPlugin / Plugin 基类
│   │   ├── PluginLoader.*   QPluginLoader 封装、JSON 元数据、类加载器
│   │   ├── PluginManager.*  插件目录扫描与依赖加载
│   │   └── ClassRegistry.*  插件级类注册表与 REG 宏
│   ├── Apps/App/            最小宿主示例（QES::Application）
│   ├── Apps/Launcher/       Windows 启动器（读 config.ini）
│   └── Plugins/             插件工程：General（基础构建）/ Business（业务）；TestPlugins 仅本地测试，不入库
├── bin/<os>/<mode>/         可执行文件、QESCore.dll、plugins/
├── lib/<os>/<mode>/         导入库、PDB 符号
├── include/Libs/QESCore/    构建时拷贝的公共头
├── .screenshots/            截图 / GIF
└── LICENSE                  MIT
```

其中 `<os>` 为 `win` 或 `linux`，`<mode>` 为 `debug` 或 `release`（由 `global.pri` 与两个 prf 决定）。

---

## 构建说明与本地路径配置

### 工程约定

- Qt 5.14.2，qmake，推荐 **C++17**；
- MSVC 全局 `/utf-8 /MP`：源码含中文注释，缺了会先报 C4819 再引发语法错；
- 除 `QESCore` 外所有目标自动链接 `-lQESCore`，不需要手写 `LIBS`；
- 构建时会把公共头拷贝到 `include/<相对 src 的路径>`，例如 `include/Libs/QESCore/`。

### 需要你按本机修改的地方（路径硬编码）

1. **`build_launcher.bat`**
   - `call "F:\VisualStudio\VC\Auxiliary\Build\vcvars64.bat"` → 改成你的 `vcvars64.bat`；
   - `cd /d "D:\Qt\QBS\src\Apps\Launcher"` 以及 `/Fe:`、`/Fo:` 里的 `D:\Qt\QBS` → 改成你的仓库路径。
   - 也可以不跑这个脚本：把 `src/Apps/Apps.pro` 里被注释的 `Launcher` 取消注释，用 qmake 一起构建。
2. **`src/Plugins/.qmake.conf`**
   - 里面可能残留 `D:/Qt/QES/...` 的绝对路径；该文件是生成物，删掉后重新对 `src/Plugins/Plugins.pro` 跑 qmake 会自动重写。
   - 不要手写提交 `.qmake.conf`（`.gitignore` 已忽略）。
3. **输出根目录**
   - 由 `global.pri` 的 `G_BIN_ROOT` / `G_LIB_ROOT` / `G_INC_ROOT` 决定，默认就在仓库内，一般不用改。
4. **`bin/config.ini`**
   - `Mode=debug|release` 决定启动器拉起哪个版本；`AppPath` / `WorkingDir` 不写时按默认规则拼。
5. **Linux 大小写与头文件前缀**
   - 头文件实际拷贝到 `include/Libs/QESCore`，而 `common_base.prf` 的 `INCLUDEPATH` 写的是 `include/libs` / `include/libs/QESCore`；
   - Windows 大小写不敏感通常能编，Linux 上请把两者统一，并确认 `#include <QESCore/...>` 的前缀与目录布局一致（例如补 `INCLUDEPATH += $$G_INC_ROOT/Libs`，或统一改用 `Libs` 命名）。
6. **插件目录约定**
   - `src/Plugins/General/` 是基础构建插件（UiFramework / Settings / Log 等），`src/Plugins/Business/` 是业务插件；
   - `src/Plugins/TestPlugins/` 只作本地测试，已从 git 移除并由 `.gitignore` 忽略，也不参与 `Plugins.pro` 的 `SUBDIRS`；
   - 新增正式插件请放进 General 或 Business，并同步对应的 `.pro` 的 `SUBDIRS`，否则 qmake 不会构建它。

### 产物与运行目录

```
bin/win/debug/
├── App.exe
├── QESCore.dll
├── Qt5*.dll              （Qt Creator 运行时可能自动从 Qt 目录加载）
└── plugins/*.dll         （插件输出目录）
```

宿主按「可执行文件目录/plugins」找插件；把插件 DLL 和主程序放在同一套目录结构下即可。

---

## 已知限制

- `invokeEvent` 无超时，跨线程目标线程不驱动队列时会一直等待，线上代码建议用 `requestEvent`；
- 跨线程处理器要求目标线程正在驱动自己的队列：工作线程的 `CppEventBus` 自带驱动线程；手动驱动线程（如 Qt 主线程）必须有事件循环 / 周期调用 `processEvents()`；
- 主线程 `setManualDriveThread` 必须在任何订阅者创建之前调用；
- `QtEventBus` 的 `QTimer` 周期泵当前被注释，只依赖 `invokeMethod(Qt::QueuedConnection)`；
- `REG` 只能写在 `.cpp`，放头文件会因多次包含产生重复定义；
- `ON` 宏在构造函数体内取 `&method`（完整类上下文），写在类体内即可；为可读性建议放在对应函数声明之后，仓库示例即如此；
- `PluginManager::loadPlugins()` 目前只匹配 `*.dll`，Linux 上加载 `.so` 需要自行修改后缀（本次未改代码）；
- `features/common_base.prf` 里仍是 `CONFIG += c++11`；如果使用 C++17 特性，请把这里提升为 `c++17`（或在你自己的 `.pro` 中覆盖）；
- 头文件目录 `include/Libs` 与 `INCLUDEPATH` 里的 `include/libs` 大小写不一致，Linux 下需统一；
- `build_launcher.bat` 中写死了 VS 与仓库绝对路径，见上文；
- `.gitignore` 忽略了 `src/Plugins/`，新插件要 `git add -f`；
- 示例宿主 `App` 目前不显示主窗口（`MainWindow` 的创建在 `main.cpp` 中被注释），主要用于验证插件加载与反射输出。

---

## Roadmap

- [x] 事件总线：事件名 + 参数签名路由、多播、同名不同参隔离
- [x] 跨线程：按订阅者亲和性自动就地执行或投递
- [x] 同步 / 异步 / 带超时请求，返回值贯通到 `AnyType`
- [x] 定向发布基础版：按接收者类型（含派生类）或指定实例过滤
- [x] 双后端：Qt 主线程走事件循环，普通线程走自带驱动线程
- [x] 插件加载（`QPluginLoader` + JSON 元数据）、类注册表与进程级反射索引
- [x] 事件运行统计（发布 / 派发 / 失败 / 丢弃 / 最大耗时）
- [ ] 定向发布完善：插件作用域隔离、token 订阅、跨插件寻址
- [ ] 插件反射 / 类反射：属性与方法元信息导出、跨插件类查询
- [ ] 事件取消、优先级、背压策略
- [ ] `QtEventBus` 的可选 `QTimer` 泵与手动驱动策略
- [ ] Linux 插件后缀（`.so`）与头文件路径大小写修复
- [ ] 单元测试与更完整的示例工程

---

## 参与贡献

1. Fork 仓库并新建分支（如 `feat/xxx`）；
2. 遵循仓库根目录的 `.clang-format` / `.clang-tidy`；
3. 不要提交 `bin/`、`lib/`、`include/`、`build*/`、`.qmake.conf` 等生成物；
4. 提交 Pull Request，说明改动动机与验证方式。

问题与建议欢迎在 Gitee / GitHub 提 Issue。

---

## License

本项目采用 **MIT License**，详见 [LICENSE](LICENSE)。Copyright (c) 2026 xiyang。
