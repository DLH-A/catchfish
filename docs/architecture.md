# catchfish 架构图集

项目使用 C++17 和 raylib。以下图示对应当前工作区的实现，覆盖主循环、单局组件、菜单与炮塔进度、事件和资源管理。每张图都可以打开原始 SVG，用于放大查看或插入实验报告。

- [总体架构](#总体架构)
- [单局核心类图](#单局核心类图)
- [界面与炮塔进度类图](#界面与炮塔进度类图)
- [组件生命周期与每帧调度](#组件生命周期与每帧调度)
- [开火、命中与捕获时序](#开火命中与捕获时序)
- [页面状态机](#页面状态机)
- [观察者模式与同步发布订阅](#观察者模式与同步发布订阅)
- [资源缓存、共享所有权与 RAII](#资源缓存共享所有权与-raii)
- [单局能量与跨局积分](#单局能量与跨局积分)

## 总体架构

`main()` 创建会话和服务，并驱动更新与绘制。`FishingSession` 处理页面流转，管理 `World` 的单局生命周期。组件通过 `Game` 访问局内数据和共享服务。 [main.cpp](../src/core/main.cpp) · [FishingSession.h](../src/core/FishingSession.h) · [GAME.h](../src/core/GAME.h)

[![总体架构图，包含程序入口、会话、玩法组件、界面、资源与本地存档](diagrams/system-overview.svg)](diagrams/system-overview.svg)

## 单局核心类图

实心菱形标在拥有对象的一侧，空心三角指向基类，虚线表示依赖。`World` 通过 `unique_ptr` 持有玩法组件。鱼群组件按值保存 `FishBase` 对象，子弹组件通过构造注入获得鱼群引用。 [World.h](../src/core/World.h) · [Component.h](../src/core/Component.h) · [FishSpawnerComponent.h](../FishSpawnerComponent.h) · [FishBase.h](../FishBase.h) · [BulletComponent.h](../BulletComponent.h)

[![单局 UML 类图，显示会话的对象组合、组件继承和子弹对鱼群的依赖](diagrams/component-classes.svg)](diagrams/component-classes.svg)

## 界面与炮塔进度类图

`MenuView` 在首次打开页面时创建图鉴或炮塔解锁视图。两者通过私有继承复用 `GuidePageView` 的绘制逻辑。解锁视图查询积分和等级，`FishingSession` 调用 `TurretProgress` 执行解锁和保存。 [MenuView.h](../src/core/MenuView.h) · [GuidePageView.h](../src/core/GuidePageView.h) · [TurretUnlockView.h](../src/core/TurretUnlockView.h) · [TurretProgress.h](../src/core/TurretProgress.h)

[![界面 UML 类图，显示菜单、两个子视图、炮塔进度与本地存档的关系](diagrams/interface-classes.svg)](diagrams/interface-classes.svg)

## 组件生命周期与每帧调度

组件注册时先注入 `Game`，再调用 `Init()`。更新和绘制按注册顺序调用活动组件，销毁时按逆序执行 `destroy()`。进入设置页后暂停玩法更新，当前局仍可绘制，主循环继续维护音频。 [World.h](../src/core/World.h) · [FishingSession.h](../src/core/FishingSession.h) · [main.cpp](../src/core/main.cpp)

[![组件生命周期图，从开局组装、更新绘制到结算和逆序销毁](diagrams/component-lifecycle.svg)](diagrams/component-lifecycle.svg)

## 开火、命中与捕获时序

炮台在松开鼠标时检查能量和冷却。成功发射进入 0.25 秒冷却，经事件总线创建子弹。子弹移动时直接调用鱼群的 `strike()`，命中才张网，扣血后捕获才派发捕获事件。 [TurretComponent.h](../TurretComponent.h) · [BulletComponent.h](../BulletComponent.h) · [FishSpawnerComponent.h](../FishSpawnerComponent.h) · [CaptureFeedback.h](../src/core/CaptureFeedback.h)

[![时序图，显示玩家松键、炮台开火、子弹碰撞和捕获反馈](diagrams/capture-sequence.svg)](diagrams/capture-sequence.svg)

## 页面状态机

`GameState` 定义页面状态，`FishingSession` 根据菜单动作、Esc 键和局内结束条件切换状态。设置页保存进入前的状态，并据此返回主菜单或继续本局。关闭窗口也可结束程序。 [GAME.h](../src/core/GAME.h) · [FishingSession.h](../src/core/FishingSession.h) · [MenuView.h](../src/core/MenuView.h)

[![六个页面状态及其转换条件](diagrams/game-state-machine.svg)](diagrams/game-state-machine.svg)

## 观察者模式与同步发布订阅

炮台和鱼群向 `EventBus` 发布事件，子弹组件和捕获反馈在初始化时订阅、在销毁时退订。`Publish()` 根据事件类型寻找订阅者，在返回前执行回调。 [EventBus.h](../src/core/EventBus.h) · [EventBus.cpp](../src/core/EventBus.cpp) · [GameEvents.h](../GameEvents.h)

[![观察者模式图，区分事件发布、订阅、同步回调和事件类型继承](diagrams/observer-pattern.svg)](diagrams/observer-pattern.svg)

## 资源缓存、共享所有权与 RAII

`ResourceManager` 以规范化路径查找资源，加载后返回共享句柄。播放通道持有源音效的句柄和播放别名。最后一个共享持有者释放源资源时，资源对象的析构函数卸载纹理或声音。 [ResourceManager.h](../src/Manager/ResourceManager.h) · [ResourceManager.cpp](../src/Manager/ResourceManager.cpp) · [AudioPlayer.cpp](../src/Manager/AudioPlayer.cpp) · [SoundResource.cpp](../src/Manager/SoundResource.cpp)

[![资源管理图，显示按路径缓存、共享句柄、音效别名和资源析构](diagrams/resource-ownership.svg)](diagrams/resource-ownership.svg)

## 单局能量与跨局积分

开局能量为 100，发射消耗能量，捕获补充能量。结算时每条鱼计 1 积分。积分从 0 开始，每级消耗 100 积分，按顺序解锁 2 至 7 级炮塔。炮塔等级决定伤害和单发能量消耗，蓄力时长决定张网范围。 [GAME.h](../src/core/GAME.h) · [FishingSession.h](../src/core/FishingSession.h) · [TurretProgress.h](../src/core/TurretProgress.h) · [TurretComponent.h](../TurretComponent.h)

[![数据流图，区分局内能量、结算积分、炮塔解锁和进度存档](diagrams/energy-and-progression.svg)](diagrams/energy-and-progression.svg)
