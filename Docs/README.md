# 留云借风洞天 · UE5 复刻 Demo

用 **Unreal Engine 5.5（C++ + 蓝图混合开发）** 复刻《原神》璃月魔神任务第一章第一幕秘境「留云借风洞天」的**关卡结构与机关玩法**，
做成一款 **10～20 分钟可通关的单人解谜垂直切片**——无战斗、无滑翔、无养成。

个人作品，用于学习与求职展示（Gameplay 程序 / 关卡策划方向）。

---

- **场景**：悬浮在青碧虚空中的空中遗迹——11 个浮空节点，靠石桥与金色光桥连成一条主环路
- **核心机制**：**旋转转盘 ×3**（③⑤⑨ 三座盘，全程 5 次旋转，把光桥一段段接出来）、**火方碑谜题 ×2**（⑥号岛「记忆顺序」三轮递增、⑩号岛「联动翻转」环形解谜）、**风场气流电梯**
- **流程结构** 正式关卡规划 11 个浮空节点，沿途 5 个宝箱。当前测试关卡用 8 项子任务串联核心玩法
- **通关条件** 打开全部 5 个宝箱后，穿过已开启的终点门


![留云借风洞天 · 关卡设计草图（11 节点拓扑）](Images/关卡设计草图.png)

> 上图为手绘关卡草图：11 个节点拓扑 + 每段桥的高差 + 玩家走位顺序。

## 技术亮点

### 1. GameFlowManager · 按业务拆分关卡管理职责

每张地图放置一个 [`BP_LY_GameFlowManager`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_GameFlowManager.cpp)。总控统一管理六个功能组件的生命周期，宝箱收集与主线任务各自维护进度，其余组件订阅对应的进度事件。

**业务依赖关系**　下层组件使用上层组件提供的状态和事件。在 UE 中，六个组件都直接挂载于总控 Actor。

```text
BP_LY_GameFlowManager
├── ChestComponent               宝箱登记、状态跟踪与开箱进度
│   └── ChestGuideComponent      从已解锁、未开启的候选宝箱中选择指引目标
└── ObjectiveComponent           主线编排、当前子任务与完成记录
    ├── ObjectiveGuideComponent  任务激活时切换主线指引
    ├── RespawnComponent         按当前任务更新重生位置与朝向
    └── CompletionComponent      全部任务完成后触发通关结算
```

- **统一生命周期**　六个组件都继承 [`ULY_GameFlowComponent`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_GameFlowComponent.h)。总控校验依赖、初始化已启用的组件，下一帧统一同步初始状态，再启动流程，退出时逆序清理。测试地图可以只启用宝箱进度和宝箱指引，无需配置整条主线。
- **两套指引共用显示逻辑**　宝箱指引根据玩家位置选取附近的可开宝箱，主线指引从当前任务读取目标。两者都通过本地 `PlayerController` 和 [`LY_GuideProjection`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_GuideProjection.h) 将世界坐标投影到屏幕，再由 [`ULY_GuideWidget`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Player/LY_GuideWidget.cpp) 统一处理图标定位和屏外箭头。角色类无需管理指引 UI。
- **主线指引配置自由**　`GuideTarget` 可自由指定任意场景 `AActor`，指引位置为目标世界坐标加上 `GuideOffset`。例如，任务要求解开一组方碑，指引可以落在操控台上方，也可以指向独立信标。目标留空时，任务仍可正常推进。

### 2. ObjectiveComponent · 用统一接口封装任务完成条件

在编辑器的 `Objectives` 数组中编排子任务，每项任务单独选择一个完成条件。[子任务组件](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_ObjectiveComponent.cpp)负责推进顺序，只关心当前条件是否达成。具体监听谁、什么算成功，都封装在条件对象中。

**完成条件的继承关系**　四种条件处于同一层级，所有谜题共用其中的 `PuzzleSolved`。

```text
ULY_ObjectiveCondition
├── ULY_Condition_ReachArea         到达区域，监听玩家进入触发盒
├── ULY_Condition_ChallengeStarted  开始挑战，监听顺序谜题的状态变化
├── ULY_Condition_EnterWindField    进入风场，监听玩家进入指定风场
└── ULY_Condition_PuzzleSolved      完成谜题，监听目标谜题的 OnPuzzleSolved
```

**谜题的继承关系**　`PuzzleSolved` 持有一个 [`ALY_Puzzle`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_Puzzle.h) 引用。各类谜题自行判定成功，通过基类提供统一的完成状态和事件。

```text
ALY_Puzzle
├── ALY_TutorialPuzzleManager    教学方碑
├── ALY_SequencePuzzleManager    多轮顺序挑战
├── ALY_ToggleRingPuzzleManager  环形联动谜题
└── ALY_ExitGatePuzzle           终点门
```

- **只监听当前任务**　任务激活时先调用 `IsSatisfied()` 检查现状，未达成才调用 `StartListening()`。条件达成后通过 `NotifySatisfied()` 通知上层，由子任务组件调用 `StopListening()` 解除订阅、记录进度并推进下一项。整个过程无需逐帧轮询。
- **两类泛用化扩展方式**　新增谜题时，继承 `ALY_Puzzle` 即可复用 [`PuzzleSolved`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_PuzzleObjectiveConditions.cpp)。新增一类完成判定时，可用 C++ 或蓝图扩展 [`ULY_ObjectiveCondition`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_ObjectiveCondition.h)，无需在主线推进逻辑里增加类型分支。

### 3. 低耦合的机关与解谜系统

**统一交互接口**　[玩家交互组件](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Player/LY_InteractComponent.cpp)通过 [`ILY_Interactable`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_Interactable.h) 查询交互资格、切换高亮、获取选项并执行操作。宝箱的单键开启和操控台的双向旋转共用一套输入与提示逻辑，具体行为由各机关实现。

```text
ALY_MechanicBase（继承 AActor，实现 ILY_Interactable）
├── ALY_Chest            宝箱，解封后可开启
├── ALY_BridgeConsole    操控台，选择顺时针或逆时针旋转
└── ALY_FirePillar       火焰方碑，可自行点亮、上报点击或锁定交互
```

**一套方碑，三种玩法**　[火焰方碑](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_FirePillar.cpp)封装交互、封印和亮灭表现。谜题管理器通过委托订阅方碑事件，决定一次点击如何影响整组机关。

| 玩法 | 管理器监听的事件 | 规则由管理器实现 |
| --- | --- | --- |
| [教学方碑](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_TutorialPuzzleManager.cpp) | 亮灭状态变化 | 方碑点亮即完成 |
| [顺序挑战](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_SequencePuzzleManager.cpp) | 玩家点击方碑 | 逐次核对目标序列，限时内全部正确才通过本轮 |
| [环形谜题](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_ToggleRingPuzzleManager.cpp) | 玩家点击暗碑 | 点亮自身并翻转左右邻碑，六碑全亮时完成。邻接关系由数组顺序和取模运算确定，可独立调整场景布局 |

**奖励通过组件复用**　三种谜题都挂载 [`ULY_PuzzleRewardComponent`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_PuzzleRewardComponent.cpp)。顺序挑战按轮次解封宝箱，教学和环形谜题在解谜完成后解锁对应机关。奖励镜头被重生打断时，组件仍会兑现奖励，并通过状态标记防止重复发放。

**旋转平台与光桥独立协作**　[旋转平台](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_RotatingBridge.cpp)通过 `BridgeSteps` 配置每个朝向连接的[光桥](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_LightPath.cpp)，每段光桥自行管理显隐动画与通行碰撞。平台收齐所有收桥完成事件后才旋转，到位后再展开新路径。即使动画时长为零、第一段桥立即回调，平台也会等本批桥段全部登记完毕再判断能否旋转。

### 4. 数据驱动的多阶段顺序谜题

[顺序谜题管理器](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_SequencePuzzleManager.cpp)用有限状态机协调镜头、方碑演示、限时输入和轮次结算。**镜头回到玩家、恢复操作后才开始计时**，调整演示节奏不会占用玩家的答题时间。

```text
解除封印 → 演示序列 → 镜头返回 → 限时输入 → 逐次判定
├── 输入正确，序列未结束    继续等待下一次输入
├── 点错或超时              重新封印，保留已完成轮次
└── 本轮全部正确            解封对应宝箱，三轮全过后通知主线
```

- **难度与演出参数**　通过 [`UDataAsset`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_PuzzleConfigDataAsset.h) 配置三轮各自的序列长度和时限，以及方碑闪烁时长、演示间隔与随机开关。启动前校验方碑编号、重复引用和参数范围。
- **无重复随机序列**　启用随机模式时，采用部分 Fisher–Yates 洗牌。每次从尚未选中的方碑中随机取一根，交换到当前序列位置。生成长度为 K 的序列只需 K 次抽取，同一轮不会重复选中方碑。
- **判定与 UI 刷新分离**　`FTimerManager` 分别调度演示、超时判定和倒计时显示。HUD 每 0.1 秒刷新一次，玩家点击时直接读取超时计时器的剩余时间，避免临界时刻根据上一帧的显示值误判。

## 我负责的部分

- **个人项目，全部由我完成**：策划与文档、关卡设计、白盒搭建、C++ 系统、蓝图表现层、地编组装、测试与优化
- **美术与音频**：AI 生成 / 免费商用素材，逐项登记在素材台账

## 项目结构

```text
LiuYun/
├── LiuYunCaveDemo/             # UE 5.5 工程（公开版本不含角色包及其专用动画）
└── Docs/                       # 设计文档与开发记录
    ├── AI_START_HERE.md       # 新对话/新 AI 第一份读这个（进度快照 + 按需查表）
    ├── 企划案/                 # 00～12 完整企划案（考据 / 规格 / 架构 / 管线）
    ├── Images/                 # 开发进度截图
    ├── Progress/               # 里程碑进度看板
    ├── DevLog.md               # 开发日志
    └── AssetCredits.md         # 素材授权台账
```

## 素材与授权

- 本项目**未使用任何从《原神》客户端提取的模型、贴图或音频**
- 所有素材来源与授权明细见 [`AssetCredits.md`](AssetCredits.md)
- 本项目为个人学习 / 作品集用途的**非商业同人作品**，与米哈游（miHoYo / HoYoverse）无关联，未获其官方赞助或认可

## 开发历程

里程碑：`M0 环境地基` → `M1 玩家手感` → `M2 白盒关卡` → `M3 交互系统` → `M4～M7 机关与谜题` → `M8 全流程组装` → `M9 美术替换` → `M10 UI / 音频` → `M11 测试打包`。

- [`DevLog.md`](DevLog.md) — 开发日志，含每天的决策与踩坑记录
- [`Progress/PROGRESS.md`](Progress/PROGRESS.md) — 里程碑进度看板
- [`Images/`](Images/) — 各里程碑截图，随开发更新

<details>
<summary>企划案分册索引（点开）</summary>

| # | 文档 | 回答什么问题 |
| --- | --- | --- |
| 00 | [目录与阅读指南](企划案/00_目录与阅读指南.md) | 按进度决定该读哪篇 |
| 01 | [项目定位与版权合规](企划案/01_项目定位与版权合规.md) | 做什么、不做什么、版权红线 |
| 02 | [关卡考据与设计](企划案/02_关卡考据与设计.md) | 原版流程、11 节点拓扑、尺寸规格 |
| 03 | [机关设计规格](企划案/03_机关设计规格.md) | 各机关逐个的交互与验收标准 |
| 04 | [蓝图与 C++ 协作](企划案/04_蓝图与C++协作.md) | 谁写逻辑、文件夹结构、核心代码 |
| 05 | [美术与资产管线](企划案/05_美术与资产管线.md) | 色板、AI 建模工作流、素材渠道、角色方案 |
| 06 | [环境搭建实操](企划案/06_环境搭建实操.md) | C 盘 / DDC / 编译器 / Git / 显卡配置 |
| 07 | [关卡搭建与地编实操](企划案/07_关卡搭建与地编实操.md) | 白盒怎么搭、光照怎么做、地编效率 |
| 08 | [开发里程碑与打卡](企划案/08_开发里程碑与打卡.md) | M0～M11 逐周任务与验收 |
| 09 | [风险与踩坑速查](企划案/09_风险与踩坑速查.md) | 卡住了怎么办 |
| 10 | [工作法与 DevLog](企划案/10_工作法与DevLog.md) | 每天怎么推进与记录 |
| 11 | [作品集与面试](企划案/11_作品集与面试.md) | 演示视频、技术文档、面试话术 |
| 12 | [附录与参考](企划案/12_附录与参考.md) | 路径、命令、编号对照 |

</details>
