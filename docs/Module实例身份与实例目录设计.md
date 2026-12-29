# Module 实例身份与实例目录 —— 详细设计

版本：v1.0（设计稿，未实施）
适用范围：QESCore / eventbus
关联文档：UiFramework 区域寻址、ModuleBridge（Qt 桥接）—— 后续补充

---

## 1. 背景与问题

当前 EventBus 的语义是**类型级广播**：

- `ON(event, Class::method)` 注册的是**类级处理器**，派发时对所有可 `dynamic_cast` 到所属类的订阅者实例生效；
- `Publisher::postTo<Target>(...)` 支持按类型过滤；`postTo(Subscriber* target, ...)` 支持按实例过滤（`Publisher.h` 的 `typedFilter` / `instanceFilter`）；
- `Subscriber` 只负责"登记到本线程总线 + 线程亲和"（`Subscriber.cpp`），**没有任何实例身份**；
- `Module` 仅继承 `Publisher` + `Subscriber`，是空壳（`Module.h`）。

由此产生三个使用问题：

1. **无法按 id 定向**：投递机制齐全，但发布方拿不到目标实例指针 —— 缺的是**寻址**，不是投递。
2. **同类多实例混乱**：多个同类型界面对象（如多个 DemoPanel）同时在线时，广播式事件"不知道该发给谁"。
3. **Module 空壳**：继承 `Publisher`/`Subscriber` 之外没有实际职责。

## 2. 目标与非目标

### 目标

- 每个 `Module` 实例拥有**进程内唯一、可读、可约定的地址**（instanceId）。
- 提供**实例目录**：地址 → 实例的查询能力，线程安全。
- 发布方**只持地址、不持指针**即可完成定向发布 / 定向同步请求。
- 现有代码零改动：未指定地址的实例自动获得匿名地址，广播语义完全不变。
- **零开销原则**：不定向的广播发布不触碰实例目录。

### 非目标

- 不改变现有派发流程、线程模型、ON/PB 宏语义。
- 不做跨进程寻址、不做对象生命周期托管（目录不持有对象所有权）。
- Qt 内置类桥接（ModuleBridge）不在本文范围，仅预留地址对齐约定。

## 3. 核心概念

### 3.1 地址（Address / instanceId）

地址是一个**分层字符串**，格式：

```
[区域路径/]实例名
```

示例：

```
panel:log                    # 业务指定：日志面板（全局唯一业务 id）
dock:left/DemoPanel/1        # 装配方分配：区域路径 + 类型名 + 序号
auto:0x0000023A              # 匿名地址：未指定时自动生成，仅供诊断
```

规则：

- **地址分两类**：
  - **语义地址**：编码期约定的稳定字符串（如 `panel:log`、`dock:left`），每次启动一致，发布方可直接写死在代码里，用于全局唯一、职责固定的对象。
  - **实例地址**：运行时分配（如 `dock:left/DemoPanel/2`），每次启动可能不同，**不允许编码期写死**，只能通过"创建返回值 / 上线事件 / 目录查询"在运行期获得（详见 7.4）。
- **业务指定地址**：由创建方显式给出，推荐 `类型:用途` 或 `区域/类型/序号` 两种形态。
- **匿名地址**：未指定时由目录自动生成（`auto:` 前缀 + 单调序号），保证唯一，**不允许**被业务用作寻址依据（仅供日志/自检）。
- 地址**大小写敏感**；字符集限定 `[A-Za-z0-9_:/#-]`，禁止空格。
- 地址在实例存活期间**不可变**（见 5.2 的设计取舍）。

### 3.2 实例目录（InstanceRegistry）

进程内单例，维护：

```
地址   → Module*      （主索引，唯一）
标签   → 地址集合      （可选辅助索引，支持按角色/能力查找）
```

职责只有三个：**登记、注销、查询**。不参与事件派发，不持有对象所有权。

与现有两张表的分工：

| 表 | 粒度 | 职责 | 现状 |
|---|---|---|---|
| `FuncRegistry` | 类级处理器 | 事件名+签名 → 处理器包装器 | 已有 |
| `ClassRegistry`（REG） | 类型 | 类型名 → 工厂函数（"怎么创建"） | 已有 |
| **InstanceRegistry** | **实例** | **地址 → 实例（"创建出来的是谁、在哪"）** | **本文新增** |

### 3.3 标签（Tag）

一个实例可携带若干标签（如 `region:dock:left`、`cap:logger`），用于"按角色找一批地址"。标签是**可选**能力，第一版可只实现地址主索引，标签索引作为第二阶段。

## 4. 接口设计（声明级）

以下为**接口契约**，不是最终实现；命名与风格对齐现有 `FuncRegistry`。

### 4.1 Module

```cpp
class QESCORE_EXPORT Module : public Publisher, public Subscriber
{
public:
    explicit Module();                          // 匿名地址（现有代码零改动）
    explicit Module(const std::string& id);     // 指定业务地址
    virtual ~Module();                          // 自动从目录注销

    /// 实例地址：进程内唯一，存活期间不变
    const std::string& instanceId() const;

    /// 是否匿名地址（仅诊断用途）
    bool hasAnonymousId() const;

    // ---- 可选：标签（第二阶段）----
    void addTag(const std::string& tag);        // 重复添加忽略
    void removeTag(const std::string& tag);
    std::vector<std::string> tags() const;

private:
    Q_DISABLE_COPY(Module)                      // 身份不可复制/移动
    std::string m_id;
};
```

要点：

- **构造即登记**：`Module(id)` 完成 `Subscriber` 总线登记后，把 `id → this` 写入目录；冲突处理见 5.1。
- **析构即注销**：`~Module()` 先从目录摘除，再进入 `~Subscriber()` 摘总线，保证"目录里的条目一定对应已登记订阅者"。
- 身份不可复制：禁拷贝/移动，避免地址随对象复制产生二义。

### 4.2 InstanceRegistry

```cpp
class QESCORE_EXPORT InstanceRegistry
{
public:
    static InstanceRegistry* instance();   // 函数内静态，进程生命周期

    /// 登记：id 冲突时返回 false（由 Module 构造调用；匿名 id 在此生成）
    bool add(Module* instance, const std::string& id);
    bool addAnonymous(Module* instance, std::string* assignedId);

    /// 注销：按指针精确匹配，幂等（Module 析构调用）
    bool remove(Module* instance);

    /// 查询：未命中返回 NULL；返回指针不保证后续存活（见 6.2）
    Module* find(const std::string& id) const;
    bool contains(const std::string& id) const;

    /// 快照：用于自检/日志/服务发现
    std::vector<std::string> allIds() const;
    std::vector<std::string> findByTag(const std::string& tag) const;  // 第二阶段

    std::size_t size() const;
    void clear();                               // 仅进程退出/测试

private:
    InstanceRegistry() = default;
    // 实现：std::unordered_map<std::string, Module*> + mutable std::mutex
    // 与 FuncRegistry 一致：快照出锁后使用，锁内不做任何回调
};
```

### 4.3 Publisher 新增定向接口

```cpp
// Publisher.h 新增（现有 postTo<T>/postTo(Subscriber*) 保留）

/// 按实例地址定向发布：目录未命中返回 false 并告警，不抛异常
template<typename... Args>
bool postTo(const std::string& instanceId,
            const std::string& pubName, Args&&... args);

/// 按实例地址定向同步请求：未命中返回空 AnyType，completed 置 false
template<typename... Args>
AnyType requestTo(const std::string& instanceId,
                  const std::string& pubName,
                  std::chrono::milliseconds timeout, Args&&... args);
```

内部流程（**复用现有机制，无新增派发路径**）：

```
postTo(id, event, args)
  → InstanceRegistry::find(id)            // 寻址：唯一新增动作
  → 命中：instanceFilter(target)           // 现有实例过滤器
  → EventBusManager::dispatchEvent(event, filter)   // 现有派发
  → 未命中：QES_LOGW + 返回 false
```

## 5. 关键设计取舍

### 5.1 地址冲突

- **指定地址冲突：登记失败，构造仍成功**（对象退化为匿名地址），同时 `QES_LOGW` 告警。
  - 理由：构造失败（抛异常/返回空）会把"寻址冲突"放大成"功能不可用"，且现有代码大量栈上/堆上直接构造，不宜引入异常路径。
  - 需要严格语义的装配方（UiFramework）可在构造前先 `contains(id)` 预检，冲突时自行决定换序号或拒绝。
- **匿名地址永不冲突**：单调序号生成。

### 5.2 地址不可变

存活期间不允许改地址（不提供 `setInstanceId`）。理由：

- 发布方可能已缓存地址，改名导致"发丢了"且难以排查；
- 需要换地址的场景（面板移动到别的区域）通过"注销旧实例 + 新地址重建"或**改标签**表达，标签才是可变信息。

### 5.3 目录不托管生命周期

- 目录存裸指针，**不延长对象寿命**；对象由创建方/装配方按现有规则管理。
- `find()` 返回的指针有效期与现有 `EventBusManager::allSubscribers()` 快照语义一致：**取出后目标可能析构**，定向派发与广播派发承担同等级的既有风险，本设计**不新增风险、也不在此解决**（如需彻底解决，另立"订阅者弱引用化"议题，影响面超出本文）。

### 5.4 跨线程

- 目录本身线程安全（互斥锁 + 快照出锁），可在任意线程登记/查询。
- **不改变执行线程语义**：定向命中的处理器仍在目标所属总线的执行线程运行（`Subscriber::affinity()` 不变）。

### 5.5 跨 DLL 与插件卸载

- `InstanceRegistry` 单例落在 QESCore（`QESCORE_EXPORT`），全进程共享一份。
- 插件卸载流程必须先销毁其全部 Module 实例（析构自动摘目录），再卸载 DLL —— 与现有"先摘总线再卸载"的约束一致，目录不引入新的卸载顺序要求。

## 6. 与现有机制的关系

### 6.1 与 ON/PB 的关系

- `ON` 仍是类级处理器注册，**不变**；定向发布时现有 `instanceFilter` 保证只有目标实例执行处理器。
- `PB` 生成的 `post_xxx()` 默认仍是广播；需要定向时调用方改用 `postTo(id, ...)`，或在后续 PB 扩展中提供定向变体（不在本文范围）。

### 6.2 与 ClassRegistry（反射）的关系

- REG 解决"按类型名创建对象"；对象若是 Module，**构造时自动获得地址并登记**，反射创建方可在创建后指定业务地址（通过带 id 的构造或装配方约定）。
- 推荐用法：**反射创建 → 装配方按声明分配区域地址**，两张表自然衔接，无重复登记。

### 6.3 与 Qt objectName 的约定（为 ModuleBridge 预留）

- 后续 Qt 桥接对象的 `instanceId` 与其代理的 `QObject::objectName` 保持一致，使"总线地址"与"Qt 对象树路径"一一对应，`findChild` 可辅助寻址。

## 7. 使用示例（示意，非实现）

### 7.1 业务指定地址 + 定向发布

```cpp
// 创建方：日志面板固定业务地址
class LogPanel : public QWidget, public QES::Module {
public:
    LogPanel() : QES::Module("panel:log") {}
    ON(clearLog, LogPanel::onClear)      // 类级处理器，不变
    void onClear();
};

// 发布方：不需要知道 LogPanel 在哪、有几个，只持地址
postTo("panel:log", "clearLog");          // 只有 panel:log 这一个实例收到
```

### 7.2 同类多实例：装配方分配区域地址

```cpp
// UiFramework 装配时（示意）：区域路径 + 类型 + 序号
new DemoPanel();   // 构造后由装配方按声明给出 dock:left/DemoPanel/1
new DemoPanel();   // dock:left/DemoPanel/2

postTo("dock:left/DemoPanel/2", "refresh", data);   // 精确命中第 2 个面板
```

### 7.3 上线自报（服务发现的轻量替代）

```cpp
// 目标上线时广播一次自己的地址，关心它的人记录：
postEvent("panelOnline", instanceId());
// 之后需要定向时即可 postTo(记录下的id, ...)
```

### 7.4 运行时 id 的编码期写法（"每次启动 id 不一样，代码怎么写"）

原则：**实例地址是运行时"传递"的值，不是编码期"写死"的值**。编码期只写三种东西：稳定语义地址、获取 id 的逻辑、id 的传递路径。

| 场景 | 编码期写法 | 类比 |
|---|---|---|
| 全局唯一对象 | 语义地址写死：`postTo("panel:log", ...)` | `findChild("objectName")` |
| 发给某区域/某类全部实例 | `findByTag("region:dock:left")` 得在线 id 列表后逐个 `postTo` | CSS 类选择器 |
| 发给我刚创建的实例 | 创建方返回 id，调用方保存：`auto id = openPanel(...); postTo(id, "refresh", d);` | 文件句柄 / socket |
| 发给后来上线的实例 | `ON(panelOnline, ...)` 里记录 id，之后使用 | 服务注册发现 |
| 说不清发给谁的通知 | 用广播或 `postTo<T>`，不要强行用 id | — |

```cpp
// 动态面板：谁创建谁就知道 id，把 id 交给需要通信的人
std::string MainWindow::onOpenPanel()          // 装配方/创建方
{
    std::string id = allocateId("dock:left/DemoPanel");  // 运行期分配
    createPanel(id);
    return id;                                  // 作为返回值/事件参数传递
}

void MainWindow::onRefresh()                   // 使用方：编码期不知道 id 值，但知道怎么拿到它
{
    postTo(m_lastPanelId, "refresh", data);    // m_lastPanelId 来自 onOpenPanel 的返回
}
```

## 8. 实施计划与验收

### 阶段划分

| 阶段 | 内容 | 依赖 |
|---|---|---|
| P1 | Module 地址 + InstanceRegistry 主索引 + Publisher::postTo(id) | 无，独立可用 |
| P2 | requestTo(id) 同步定向 + 目录自检接口（allIds/size） | P1 |
| P3 | 标签索引 + findByTag | P1 |
| P4 | UiFramework 区域地址分配 + ModuleBridge 地址对齐 | P1 + UiFramework 改造 |

### 验收用例（P1）

1. 未指定地址的旧代码：编译行为不变，广播命中全部实例（回归）。
2. 指定地址实例：`postTo(id)` 仅命中该实例；同名类型其余实例不执行。
3. 地址冲突：第二个同 id 实例登记失败并告警，退化为匿名地址，不影响广播。
4. 析构后定向：目标析构后 `postTo(id)` 返回 false，不崩溃、不投递。
5. 跨线程：工作线程实例登记地址，GUI 线程 `postTo(id)`，处理器在目标所属总线线程执行。
6. 广播零开销：无定向调用时目录不被访问（可用计数断言/代码走查）。

## 9. 风险与后续议题

- **裸指针快照的存活竞态**：与现有 `allSubscribers()` 同级，后续可统一评估"订阅者弱引用化"。
- **地址治理**：地址全靠约定，需在 UiFramework 装配层集中生成分层地址，避免散落硬编码；建议后续补一份《地址命名规范》。
- **PB 定向变体**：`postTo(id)` 目前绕开 PB 生成的便捷函数，是否给 PB 增加 `postTo_xxx(id, ...)` 变体，待 P4 评估。
