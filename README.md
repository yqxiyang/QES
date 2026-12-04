# QES · Qt 插件化事件总线框架

**关键词 / Keywords**：Qt 插件框架 · 事件总线 · 事件循环 · 发布订阅 · 跨线程事件投递 · 线程亲和性 ·
插件化 · 类反射 · 类注册表 · Qt5 · C++17 · qmake
`Qt plugin framework` · `event bus` · `event loop` · `publish-subscribe` · `pub-sub` ·
`cross-thread dispatch` · `thread affinity` · `plugin reflection` · `class registry` · `qmake`

> 当前阶段：**事件循环 / 事件总线已完整可用**；定向发布、插件反射与类反射已有雏形，仍在完善。

---

## 1. 事件循环体系总览

框架里没有"全局唯一"的事件循环，而是**每个线程一个总线、每条总线一个事件循环**，
再由 `EventBusManager` 在派发时跨线程转发。这是整套机制的核心。

```
                    Publisher（发布侧，任意线程）
             postEvent / invokeEvent / postTo / requestEvent
                              │
                              ▼
                    WorkVisitorEvent<Args...>
                 RouteKey = 事件名 + 参数类型签名(typeid)
                              │
                              ▼
        ┌──────────── EventBusManager::dispatchEvent / requestEvent ────────────┐
        │                                                                       │
        │  FuncRegistry::find(key) ──► 该签名下的全部处理器                      │
        │                                                                       │
        │  ① 静态 / 全局处理器：无对象归属 → 调用线程就地执行一次                 │
        │                                                                       │
        │  ② 成员处理器：遍历 allSubscribers()（所有线程总线上的订阅者）          │
        │        ├─ SubscriberFilter 过滤（定向发布用）                          │
        │        ├─ accepts(sub)：handler 所属类能否绑定该订阅者                  │
        │        └─ affinity() == 当前线程 ?                                    │
        │               ├─ 是 → 就地调用（绝不自等）                             │
        │               └─ 否 → sub->bus()->post(λ)                             │
        └───────────────────────────────────┬───────────────────────────────────┘
                                            │
                   ┌────────────────────────┴────────────────────────┐
                   ▼                                                 ▼
          CppEventBus（工作线程）                            QtEventBus（GUI 主线程）
       deque 队列 + 条件变量 + 驱动线程                  deque 队列 + QTimer 周期消费
       run() → exec() 循环取任务                       保证 handler 仍在 GUI 线程执行
```

**设计要点**

- 订阅者从"所有线程的总线"里收集，只查当前线程会漏掉跨线程订阅者；
- 分派前先看订阅者亲和性，同线程就地产出结果，跨线程才进队列；
- 事件对象用 `shared_ptr` 共享所有权，跨线程任务各自持有一份，执行完自动释放；
- 任务出队后还会用 `containsSubObject` 复核一次，避免订阅者已析构导致的悬空。

---

## 2. 事件路由：事件名 + 参数签名

`RouteKey` 由两部分组成，同名但参数不同的订阅互不干扰：

| 组成 | 示例 | 来源 |
|---|---|---|
| 事件名 | `"add"` | 订阅 / 发布时传入 |
| 参数签名 | `typeid(std::tuple<int,int>).name()` | 登记侧 `FunctionTraits::ArgsTuple`，发布侧 `decay<Args>...` |

两侧都会先经过 `DecayTuple` 归一化，因此 handler 写成 `const std::string&`
而发布传 `std::string` 也能命中。

---

## 3. 两种总线后端

| | `CppEventBus` | `QtEventBus` |
|---|---|---|
| 适用线程 | 普通工作线程 | Qt GUI 主线程 |
| 队列 | `std::deque<Task>` + `mutex` + `condition_variable` | `std::deque<Task>` + `QTimer` 泵 |
| 谁消费 | 总线自带驱动线程，`exec()` 循环 | 所属 Qt 线程，`invokeMethod` 立即唤醒 + 定时兜底 |
| 带来什么 | 使用方完全不用写线程 / 循环 | 界面订阅始终在 GUI 线程执行，可安全碰控件 |
| 生命周期 | 构造即启动，析构 `quit + closeWait` | 随 Qt 对象树销毁 |

选择逻辑在 `EventBusManager::getEventBus()`：
`isManualDriveThread(threadId)` 为真走 Qt 后端，否则走 C++ 后端。

主线程必须被标记为手动驱动，`QES::Application` 已在加载插件前调用
`setManualDriveThread`，自定义宿主需要自己补这一步。

---

## 4. 四种发布方式

| 接口 | 语义 | 返回值 | 阻塞 |
|---|---|---|---|
| `postEvent(name, args...)` | 异步广播 | 丢弃 | 否 |
| `invokeEvent(name, args...)` | 同步，等所有处理器（含跨线程） | 第一个非空结果 | 是（无超时） |
| `postTo<Target>(name, args...)` | 定向：只发给能 `dynamic_cast` 到 Target 的订阅者 | 丢弃 | 否 |
| `postTo(instance, name, args...)` | 定向：只发给指定订阅者 | 丢弃 | 否 |
| `requestEvent(name, timeout, args...)` | 同步 + 超时 | 第一个非空结果 | 最多等 timeout |

**返回值聚合规则**：同线程结果优先，其次取跨线程收集到的第一个非空值。

**requestEvent 的跨线程同步**：用一个共享的 `RequestSync`（mutex + condition_variable + pending 计数）。
同线程订阅者永远走就地调用分支，`pending` 保持 0，`wait()` 立即返回 —— 所以**请求接口不会等自己**。

---

## 5. 订阅者生命周期

```cpp
Subscriber::Subscriber() : m_bus(EventBusManager::getCurrentEventBus()) { m_bus->addSubObject(this); }
Subscriber::~Subscriber() { forEachEventBus(... removeSubObject(this) ...); }
```

- 构造时登记到**当前线程**的总线（不存在则自动创建并驱动）；
- `affinity()` 返回总线的执行线程，派发时据此决定就地还是投递；
- 析构时从所有总线摘除，避免残留失效指针；
- `EventBusThreadScope` 可在线程入口做"创建 → 使用 → 注销"的 RAII 配对。

---

## 6. 快速上手

### 订阅

```cpp
class Test : public QObject, public QES::Module   // Module = Publisher + Subscriber
{
    Q_OBJECT
public:
    int add(int a, int b);

    ON(add, add)      // 必须写在 add 声明之后：宏内部要取 &add
};
```

`ON` 同时生成内省类型 `Test::QesSubscribe_add`（含 `args` 参数 tuple），
其他模块可通过它得知该类订阅了什么事件、参数是什么。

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

注册信息汇总为 `fwdetail::Entry{name, create}`，通过 `IPlugin::classInfo()` 交给宿主，
可按类名创建实例。

---

## 7. 目录与构建

```
QES/
├── QES.pro                 顶层 subdirs 工程
├── global.pri              全局路径（bin / lib / include 根目录）
├── features/
│   ├── common_base.prf     公共配置：输出目录、头文件拷贝、-lQESCore、MSVC /utf-8
│   ├── comm_build.prf      应用配置
│   └── plugin_build.prf    插件配置（输出到 plugins 子目录）
├── src/Libs/QESCore/       核心库
│   └── private/            CppEventBus / QtEventBus / Thread（不外暴露 Qt）
├── src/Plugins/            Plugin1 / Plugin2 / UiPlugin
├── src/Apps/App/           Qt 界面示例
├── bin/<os>/<mode>/        可执行文件、QESCore.dll、plugins/
├── lib/<os>/<mode>/        导入库、符号
└── include/libs/QESCore/   公共头副本（构建时生成）
```

- Qt 5.14.2，qmake，要求 **C++17**
- MSVC 全局 `/utf-8 /MP`：源码含中文注释，缺了会先报 C4819 再引发语法错
- 除 `QESCore` 外所有目标自动链接 `-lQESCore`，不需要手写 `LIBS`

---

## 8. 当前状态

已实现

- 事件总线：事件名 + 参数签名路由，多播，同名不同参隔离
- 跨线程：按订阅者亲和性自动就地执行或投递到目标线程队列
- 同步 / 异步 / 带超时请求，返回值链路贯通到 `AnyType`
- 定向发布基础版：按接收者类型（含派生类）或指定实例过滤
- 双后端：Qt 主线程走 QTimer 泵，普通线程走自带驱动线程
- 插件加载（`QPluginLoader` + json 元数据）、类注册表雏形

规划中

- **定向发布完善**：插件作用域隔离、token 订阅、跨插件寻址
- **插件反射 / 类反射**：按类名创建、属性与方法元信息导出、跨插件类查询
- 事件取消、优先级、背压策略
- `features/common_base.prf` 的 `c++11` 提升到 `c++17`（源码实际已依赖 C++17）

---

## 9. 已知约束

- `ON` 必须写在成员函数声明之后，否则 `decltype(&func)` 找不到符号；
- `REG` 只能写在 `.cpp`，放头文件会因多次包含产生重复定义；
- `invokeEvent` 无超时，跨线程目标线程不驱动队列时会一直等待，线上代码建议用 `requestEvent`；
- 主线程 `setManualDriveThread` 必须在任何订阅者创建之前调用；
- 工程文件中的 `MainWindow.cpp` 与磁盘 `mainwindow.cpp` 大小写不一致，Windows 可编，
  切换大小写敏感文件系统时需修正；
- 项目已更名为 QES，但仓库目录与 `build_launcher.bat` 中的绝对路径仍为 `D:\Qt\QBS`。
