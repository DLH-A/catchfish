# 捕鱼游戏的面向对象技术与设计模式

一次命中可能只出现渔网，也可能同时出现多组金币。这个差别可以用来理解项目的职责划分。鱼群组件判定命中和捕获，事件总线通知订阅者，反馈组件播放动画和音效。单局结束后，回合控制器再把捕获数量计入跨局积分。

本文以这一过程为例，介绍 C++17 和 raylib 在项目中的具体用法。完整类图和时序图见[架构图集](architecture.md)。

## 一、开始一局时，谁创建并管理对象？

[`main()`](../src/core/main.cpp) 创建资源管理器、音频播放器和事件总线，把它们的地址存入 [`Game`](../src/core/GAME.h)。[`FishingSession`](../src/core/FishingSession.h) 持有对 `Game` 的引用，负责页面切换、回合计时、结算及存档。

玩家点击“开始捕鱼”后，`FishingSession::start()` 创建一个新的 [`World`](../src/core/World.h)，依次注册四个组件。以下代码摘自该函数。

```cpp
auto &school = round_->add<FishSpawnerComponent>();
turret_ = &round_->add<TurretComponent>(progress_.unlockedLevel());
bullets_ = &round_->add<BulletComponent>(school);
feedback_ = &round_->add<CaptureFeedback>();
```

- **组合与所有权**。回合控制器通过 `unique_ptr<World>` 拥有当局世界，世界通过 `vector<unique_ptr<Component>>` 拥有组件。上面的三个成员指针仅用于访问组件，释放由世界负责。
- **依赖注入**。子弹组件通过构造函数接收鱼群引用 `school`，命中时可直接查询结果。它无需创建鱼群，也不负责释放鱼群。
- **模板化创建**。`World::add<T>()` 用可变参数模板和 `std::forward` 转发构造参数，再统一执行 `setGame()`、`Init()` 和登记，最后返回对象引用。示例中取地址的 `&` 正是为了把引用对应的对象地址保存下来。

背景和菜单由 `FishingSession` 直接持有，因此结束一局、销毁 `World` 后仍能绘制结算页。图鉴和炮塔解锁视图由 [`MenuView`](../src/core/MenuView.h) 在第一次打开时创建，之后复用。

## 二、面向对象技术在源码中的体现

| 技术 | 具体实现 | 解决的问题 |
| --- | --- | --- |
| 封装 | [FishBase](../FishBase.h) 将生命值、位置和运动方向设为私有成员，对外提供 `hit()`、`damage()`、`caught()` | 命中判定和捕获条件由鱼对象维护，调用者无需直接修改生命值 |
| 公有继承 | 鱼群、炮塔、子弹和反馈组件都继承 [Component](../src/core/Component.h) | 四个组件遵循相同的生命周期接口 |
| 运行时多态 | [World](../src/core/World.h) 通过基类指针调用虚函数，派生类用 `override` 重写 | 同一段循环可以依次更新鱼群、处理输入、移动子弹和推进动画 |
| 抽象类 | [BaseEvent](../src/core/EventBus.h) 声明纯虚函数 `GetType() const = 0`，各事件提供具体实现 | 总线通过统一接口确定事件类型 |
| 私有继承 | [FishGuideView](../src/core/FishGuideView.h) 和 [TurretUnlockView](../src/core/TurretUnlockView.h) 私有继承 [GuidePageView](../src/core/GuidePageView.h) | 两个页面复用布局、预览和信息框绘制逻辑，对外各自提供交互接口 |

### 为什么组件用继承，鱼种用数据表？

组件的行为不同。下面这段 [World::update()](../src/core/World.h) 只依赖基类接口，实际执行哪个更新函数由对象的动态类型决定。

```cpp
void update(float dt) {
    for (auto &c : components_)
        if (c->isActive)
            c->update(dt);
}
```

鱼种之间的主要差异是贴图、帧数、速度、生命值和奖励。[FishCatalog](../src/core/FishCatalog.h) 用 `FishSpecies` 保存这些参数，游戏和图鉴读取同一份定义。普通鱼种共用 `FishBase` 的行为，没有为每个品种建立派生类。黄金鲨还由鱼群组件处理特殊生成规则和着色效果。

## 三、从一次命中理解观察者模式

![发射、命中和捕获过程中的对象调用顺序](diagrams/capture-sequence.svg)

项目用同步发布订阅实现观察者机制。组件在 `Init()` 中通过 `Subscribe()` 登记回调。[EventBus::Publish()](../src/core/EventBus.cpp) 查询事件类型并在当前调用中逐个执行回调。回调执行完毕，发布者才继续运行。

| 触发时机 | 发布者和事件 | 订阅者的操作 |
| --- | --- | --- |
| 成功发射 | [TurretComponent](../TurretComponent.h) 发布 `EVENT_TURRET_FIRE` | [BulletComponent](../BulletComponent.h) 将新子弹加入容器 |
| 命中目标 | [FishSpawnerComponent](../FishSpawnerComponent.h) 发布 `EVENT_NET_OPENED` | [CaptureFeedback](../src/core/CaptureFeedback.h) 记录渔网位置、直径和动画时间 |
| 一条鱼被捕获 | 鱼群组件先增加能量和捕获数量，再发布 `EVENT_FISH_CAUGHT` | 反馈组件记录金币动画，音效可用时播放捕获音效 |

**例如，一次蓄力攻击命中目标并捕获三条鱼。** `strike()` 在找到目标后发布一次开网事件，随后逐条结算伤害，每捕获一条鱼就发布一次捕获事件。结果是一张网、三组捕获反馈，捕获计数增加三。若只命中但没有捕获，仍会出现渔网。

这里也能看出直接调用和事件通知各自的用途。子弹组件需要立即知道是否命中，以决定是否移除子弹，所以直接调用 `school_.strike()` 并读取返回值。鱼群组件无需等待动画播放结果，因此用事件通知反馈组件。

## 四、页面状态与资源生命周期

### 暂停和结算有什么区别？

[`GameState`](../src/core/GAME.h) 定义主菜单、捕鱼、设置、结算、鱼类图鉴和炮塔解锁六个状态。[`FishingSession::update()`](../src/core/FishingSession.h) 处理菜单动作与 Esc 键，仅在捕鱼状态推进单局计时和组件更新。

| 操作 | 当前世界 | 后续行为 |
| --- | --- | --- |
| 局内打开设置 | 保留，停止更新，取消蓄力 | 通过 `previous_` 返回原状态，可以继续本局 |
| 主菜单打开设置 | 尚未创建 | 返回主菜单，不会启动一局 |
| 超时、手动结束，或能量耗尽且子弹与反馈已清空 | 结算后释放 | 按捕获数量增加积分，进入结算页 |
| 再来一局 | 创建新世界 | 重置当局能量、捕获数、档位和时间，保留已解锁等级 |

单局能量和跨局积分采用不同规则。捕获时增加的能量取决于鱼种奖励。结算时 [TurretProgress](../src/core/TurretProgress.h) 按捕获条数增加积分，保存积分和已解锁等级。详见[能量与积分图](diagrams/energy-and-progression.svg)。

### 为什么结束一局后还要退订？

事件总线的生命周期跨越多局，订阅回调通过 Lambda 捕获组件的 `this` 指针。如果旧组件销毁后仍保留回调，下一局发布同类事件时就可能访问失效对象。

`World` 析构时按注册的逆序调用 `destroy()`。反馈组件和子弹组件在这里退订，鱼群组件释放着色器。随后智能指针负责销毁各对象。基类的虚析构函数保证通过基类指针释放派生对象时能执行完整的析构过程。

图片和声音采用共享所有权。[ResourceManager](../src/Manager/ResourceManager.cpp) 按路径缓存资源，调用者持有共享句柄。清空缓存后，其他持有者仍可保留资源。最后一个持有者释放句柄时，资源对象的析构函数负责清理底层资源。这是 RAII 在项目中的应用。

## 五、答辩时如何准确描述设计模式？

| 名称 | 在本项目中的判断 |
| --- | --- |
| 观察者模式 | 通过事件总线实现发布订阅。发布者按事件类型通知，订阅者提供回调 |
| 组件模式 | `World` 组合并调度带有行为的组件。项目没有将实体、纯数据组件、系统三者分离到完整的 ECS 架构中 |
| 游戏循环 | `main()` 每帧更新回合和音频，再调用绘制函数，直至退出 |
| 有限状态机 | 采用枚举和条件分支组织页面切换。没有为每个状态定义独立的状态类，因此不宜称为经典 GoF 状态模式 |
| 工厂式创建 | `World::add<T>()` 统一对象创建流程，具体类型由调用方指定。没有通过创建者子类重写工厂方法 |
| 资源共享与享元思想 | 多条鱼可共享同一张贴图，同时各自保存位置和生命值。源码直接实现的是资源缓存与共享所有权 |
| 延迟初始化 | `MenuView` 在首次打开图鉴或解锁页时才创建对应视图 |

**常见追问：如果要增加捕获统计，应该修改哪里？**

如果只需要统计每局的捕获总数，可以直接读取 `Game::catches`。如果要按鱼种统计，需要先给 [FishCaughtEvent](../GameEvents.h) 补充鱼种标识。目前事件只携带位置和奖励，不能可靠地区分鱼种。随后可由统计组件订阅该事件，在销毁时退订，无需把统计逻辑写进金币动画中。
