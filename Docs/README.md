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

### 1. GameFlowManager · 总控与当前关卡规则解耦合化

最初我打算把这张地图的任务顺序、开箱数量、风场解锁和终点判定都写进 [`GameFlowManager`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_GameFlowManager.cpp)。设计测试关卡时，我发现这会让总控依赖整张地图的布局，使总控的可迁移性和可复用性就会为0。**如果只想验证开箱后能否乘风上升，为什么还要把前面几座岛的任务和机关都配齐？**

我分三步把具体关卡的规则移到了各自负责的对象中。

1. **任务顺序交给地图配置。** 每张地图在 `ObjectiveComponent` 的 `Objectives` 数组中编排任务。测试关卡从 7 项扩到 8 项时，直接在末尾追加“进入终点门”，总控无需识别平台编号或任务名称。
2. **解锁规则交给机关。** “累计开了四个宝箱”和“指定的四个宝箱都已打开”是两个不同的条件。[风场](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_WindField.cpp)和[终点门](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_ExitGatePuzzle.cpp)各自监听 `RequiredChests` 中的宝箱。按正式关卡设计，风场要求 1～4 号箱，终点门要求全部五箱。即使玩家先开了 5 号箱，也不能替代缺少的 4 号箱。
3. **通关判定与结算分开。** 五箱开齐只解除门的阻挡。玩家进门后，终点门才报告谜题完成。主线完成最后一项任务后广播 `OnAllObjectivesCompleted`，[结算组件](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_CompletionComponent.cpp)收到事件再显示通关界面。

**总控保留跨关卡通用的职责。** 六个组件都挂在总控 Actor 上，继承 [`ULY_GameFlowComponent`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_GameFlowComponent.h)。总控按地图配置启用组件，统一校验依赖、初始化、同步初始状态和启动流程，退出时逆序清理。下面按业务依赖展示各组件的分工。

```text
BP_LY_GameFlowManager
├── ChestComponent               宝箱登记、状态跟踪与开箱进度
│   └── ChestGuideComponent      从已解锁、未开启的候选宝箱中选择指引目标
└── ObjectiveComponent           主线编排、当前子任务与完成记录
    ├── ObjectiveGuideComponent  任务激活时切换主线指引
    ├── RespawnComponent         按当前任务更新重生位置与朝向
    └── CompletionComponent      全部任务完成后触发通关结算
```

拆分后，测试地图只需给风场绑定一个可开启的宝箱，就能验证解锁和上升。如果还想看宝箱指引，在总控启用宝箱进度和宝箱指引，登记该宝箱并勾选指引即可。两种测试都无需配置主线。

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
ALY_Puzzle (公共PuzzleSolved接口）
├── ALY_TutorialPuzzleManager    教学方碑
├── ALY_SequencePuzzleManager    多轮顺序挑战
├── ALY_ToggleRingPuzzleManager  环形联动谜题
└── ALY_ExitGatePuzzle           终点门
```

- **只监听当前任务**　任务激活时先调用 `IsSatisfied()` 检查现状，未达成才调用 `StartListening()`。条件达成后通过 `NotifySatisfied()` 通知上层，由子任务组件调用 `StopListening()` 解除订阅、记录进度并推进下一项。整个过程无需逐帧轮询。
- **两类泛用化扩展方式**　新增谜题时，继承 `ALY_Puzzle` 即可复用 [`PuzzleSolved`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_PuzzleObjectiveConditions.cpp)。新增一类完成判定时，可用 C++ 或蓝图扩展 [`ULY_ObjectiveCondition`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/GameFlow/LY_ObjectiveCondition.h)，无需在主线推进逻辑里增加类型分支。

### 3. 解谜系统 · 管理器低耦合化编排规则，机关执行指令并回报结果

**管理器持有一组机关的引用，向它们下发指令，同时订阅它们的事件。** 机关只负责自身行为，通过 UE 多播委托报告玩家输入或动作完成。这样，方碑无需知道自己属于哪种谜题，光桥也无需知道平台下一步要转向哪里。

[玩家交互组件](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Player/LY_InteractComponent.cpp)通过 [`ILY_Interactable`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_Interactable.h) 把交互交给玩家选中的[方碑](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_FirePillar.cpp)。方碑可以自行点亮，也可以只上报点击，把决定权交给管理器。

| 谁管理 | 管理器监听什么 | 管理器如何控制方碑 |
| --- | --- | --- |
| [教学谜题管理器](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_TutorialPuzzleManager.cpp) | 单根方碑的 `OnLitChanged` | 方碑自行点亮，管理器只观察亮灭状态并判定完成 |
| [顺序挑战管理器](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_SequencePuzzleManager.cpp) | 五根方碑的 `OnPillarPressed` | 演示时锁定输入并依次点亮方碑，答题时接管点击判定，控制亮灯反馈 |
| [环形谜题管理器](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_ToggleRingPuzzleManager.cpp) | 六根方碑的 `OnPillarPressed` | 只允许点击暗碑，按数组顺序找到左右邻碑，点亮自身、翻转邻碑，再更新可交互集合 |

**同一次解谜完成，可以有多个监听者。** 环形谜题全亮时，管理器广播 `OnPuzzleSolved`。当前任务的 `PuzzleSolved` 条件收到事件后通知主线推进。挂在谜题管理器上的[奖励组件](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_PuzzleRewardComponent.cpp)则负责解封宝箱和操控台。

```text
旋转桥谜题上下级：
操控台   ── RotateStep(方向) ─────────────────────→ 旋转平台
旋转平台 ── Retract / GrowIn ─────────────────────→ 各段光桥
```

[操控台](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_BridgeConsole.cpp)只需指定目标平台。[旋转平台](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_RotatingBridge.cpp)通过 `BridgeSteps` 配置每个朝向关联的桥段，负责“收桥 → 旋转 → 伸桥”的顺序。每段[光桥](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Mechanics/LY_LightPath.cpp)自行管理显隐动画与通行碰撞。

### 4. 数据驱动的多阶段顺序谜题

[顺序谜题管理器](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_SequencePuzzleManager.cpp)用有限状态机协调镜头、方碑演示、限时输入和轮次结算。**镜头回到玩家、恢复操作后才开始计时**，调整演示节奏不会占用玩家的答题时间。

```text
解除封印 → 演示序列 → 镜头返回 → 限时输入 → 逐次判定
├── 输入正确，序列未结束    继续等待下一次输入
├── 点错或超时              重新封印，保留已完成轮次
└── 本轮全部正确            解封对应宝箱，三轮全过后通知主线
```

- **难度与演出参数**　通过 [`UDataAsset`](../LiuYunCaveDemo/Source/LiuYunCaveDemo/Puzzle/LY_PuzzleConfigDataAsset.h) 配置三轮各自的序列长度和时限，以及方碑闪烁时长、演示间隔与随机开关。启动前校验方碑编号、重复引用和参数范围。
- **无重复随机序列**　启用随机模式时，采用 Fisher–Yates 洗牌。数组从后往前依次抽一个 1 到 i 之间的角标进行交换。生成长度为 K 的序列只需 K 次抽取，同一轮不会重复选中方碑。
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
