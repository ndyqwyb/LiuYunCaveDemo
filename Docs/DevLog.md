# 开发日志 DevLog

> 规则：每天收工前写一份。三个月后你会忘记自己为什么这么设计，这是唯一的记忆。
>
> **写法要求（给 AI / 给自己）**
> - **一天只写一份**：当天多次收工也合并进同一个日期条目，不再另起「第二轮 / 第四轮」。
> - **精简优先**：一行一件事，只留结论与事实，不写过程叙述；同一件事不重复记。
> - **模板不必每项都写**：没有卡点就省略「卡在哪」；当天已把阶段工作做完、没有明确下一步，就省略「明天第一件事」。
> - 「今天做了」按重要性排序；截图非必填。
> - **AI 读本文件时只看文字，不要读图**：截图是给人看的，读图只会浪费 token，且不影响任务执行。

## 模板（复制粘贴用）

### YYYY-MM-DD

- **今天做了**：（必填，一行一件事，按重要性排序）
- **卡在哪 / 怎么解决**：（有卡点才写）
- **明天第一件事**：（有明确下一步才写，阶段做完可省）
- **截图**：（可选，压到 500 KB 内放进 `Images/`，命名见 `Images/README.md`）

---

## 记录

### 2026-09-26

- **今天做了**：企划案 v0.1 → v0.2（20 章），整合为 `Docs/企划案/` 00～12，去重 + 补验收标准/常见坑。
- **重大决策**：删战斗；删滑翔（风场改为气流电梯）；关卡方向由「洞穴」改为「青碧虚空浮空遗迹」；角色用 VRoid 原创，不用官方模型。
- **卡在哪 / 怎么解决**：`BaseEngine.ini` 迁移 DDC **实测无效**——UE 5.5 由 Zen 层决定路径，必须设环境变量 `UE-LocalDataCachePath` / `UE-SharedDataCachePath`（已写进 `06` 的 6.7）。
- **明天第一件事**：重启引擎，确认 `E:\UE_DDC\Local\Zen` 开始增长后，删 C 盘旧 `Zen\Data`（**别删同级的 `Zen\Install`**）。

### 2026-09-27

- **今天做了**：`M0 环境地基` ✅（工程结构核对、git 初始化、首次编译打包通过）；`M1 玩家手感` ✅（Content 扁平化、玩家改为 C++ 基类 `ALY_PlayerCharacter` + 蓝图、手感参数集中到蓝图 `LY|Player`；tag `M1`，commit `e2d9074`）。
- **定稿**：机关交互 1 `A1+B2` / 2 `A2+B1` / 4 `A1+B1` / 5 `B1` / 6 `A1+B1`，新增复用件 `ALY_Seal`（无碰撞）；关卡以手绘 `Docs/关卡设计草图.png` 为唯一拓扑依据，交互件按真人尺度重做（火方碑总高 ≈220）；转盘左 −90° / 右 +90°；风场双向通行（⑧→⑦ 自由落体）；累计 4 箱开风场。
- **关键判断**：视觉与碰撞分离（碰撞留蓝图根组件，换网格不动动线）；白盒期不做背景，天空球 + 雾 + 远景剪影留到 M9。
- **截图**：本轮定稿用的 11 节点手绘草图（拓扑真值，企划案 `02` 的 2.1 也引用这张）。

  ![留云借风洞天 · 关卡设计草图 —— 11 节点拓扑 + 玩家顺序](关卡设计草图.png)

- **明天第一件事**：建 `Content/Maps/L_LY_Blockout`（Empty Level，关 World Partition）→ Kill Z `-2000` + World Bounds Checks → 放 PlayerStart（①号石厅一端，Z 高于地面 100～200 uu）→ 基础光照（Directional Light + SkyLight + SkyAtmosphere）→ 搭 ① 石厅与 ② 火方碑岛白盒。

### 2026-09-28

- **今天做了**：M2开始，建level，设置+打光+白盒搭建大部分底座和连接
- **截图**：![白盒](Images/M2_blockout_persp.png)
- **明天第一件事**：白盒摆完底座，开始做机关占位

### 2026-10-04

- **今天做了**：M2 白盒全部搭完（11 节点平台 + 11 条连接 + 全部机关占位：火方碑 / 操控台 / 宝箱 / 谜题石碑 / 风场 / 转盘残段 / 终点门）；新建占位材质 `Content/Dev/M_LY_Blockout_Color`（Unlit）+ 4 个颜色实例 `MI_LY_Blockout_Red / Gold / Blue / Green`；平台与连接改用关卡内实际位置（企划案原坐标不准），Actor 命名与 Outliner 归组统一对齐 ①–⑪ 编号。
- **卡在哪 / 怎么解决**：09-28 搭完的那批白盒当时没存盘、差点整批丢失（`L_LY_Blockout.umap` 时间戳一直停在 09-28）；Ctrl+Shift+S 存盘后确认落地，此后收工先存盘再走。
- **截图**：![M2 白盒完成（俯视）](Images/M2_blockout_final.png)
- **明天第一件事**：跑完整动线并计时（①→②→③→④→⑤→⑥→⑤→④→⑤→⑦→⑧→⑨→⑩→③→⑪，验收 12–18 min）；故意坠一次验证 Kill Z；随后把白盒复制冻结为 `L_LY_Domain` 并打 tag `M2`。

### 2026-10-05

- **今天做了**：M3 交互系统主体完成 —— 新建接口 `ILY_Interactable`（`CanInteract` / `Interact` / `GetInteractPrompt` / `SetHighlighted`）+ 玩家组件 `ULY_InteractComponent`（Timer 每 0.1s 从相机打 `Visibility` 射线，目标变化广播 `OnInteractTargetChanged`）。
- **今天做了**：`ALY_PlayerCharacter` 挂组件 + 绑 E 键；关卡内摆临时测试物，按 E 已能触发（截图）。
- **今天做了**：组件新增 `OnInteractPerformed` 广播——「交互成功」只由 C++ 宣布，蓝图拿它做按下的即时反馈
- **决策**：射线仍从相机出发（保留屏幕正中心瞄准），长度 = 相机到角色距离 + `InteractRange`
- **卡在哪 / 怎么解决**：蓝图一旦实现 `Can Interact` 就绕过 C++ 的默认 true，**必须连 Return 并勾 true**，否则永远锁不上目标（调试线恒为黄色）。
- **卡在哪 / 怎么解决**：Live Coding 热重载给父类加组件后 `BP_LY_PlayerCharacter` 存盘失败 → 完全重启编辑器即恢复；以后加组件后直接重启。
- **结论**：PIE 全屏（F11）角色偏右、Standalone 正常 = PIE 窗口 / DPI 缩放问题，打包无影响，不动相机。
- **明天第一件事**：做 `WBP_LY_InteractPrompt`（`FadeIn` / `FadeOut`（含闪光）/ `Pulse` 三条动画）+ 玩家蓝图接线（`OnInteractTargetChanged` 管显示隐藏、`OnInteractPerformed` 播 `Pulse`），跑完 M3 四条验收后打 tag `M3`。
- **截图**：![M3 交互测试：按 E 触发交互](Images/M3_interact_success.jpg)

### 2026-10-15

- **今天做了**：M3 交互提示 UI 收尾 —— `WBP_LY_InteractPrompt`（E 键圆底 + 提示文字圆角底，半透明黑）+ 三条动画 `FadeIn` / `FadeOut` / `PulseKey`；玩家蓝图接线：`OnInteractTargetChanged` 管显示/隐藏/换文字，`OnInteractPerformed` 播 `PulseKey`。
- **今天做了**：统一三类可交互物的反馈 —— ①②（永久 / 暂时不可交互）交互后物品 `CanInteract` 返回 false，组件重算丢失目标 → `FadeOut`；③（仍可交互）目标不变 → 只播 `PulseKey`。三类共用一套逻辑，物品自己决定 `CanInteract`，未新增接口。
- **决策**：放弃材质渐变方案，改用两个独立 Border；放弃 `JustInteracted` + `FlashOut` 方案（组件只在「目标变化」时广播，第③类目标不变收不到事件，UI 无法反馈）。
- **卡在哪 / 怎么解决**：按 E 无 UI 反应 = 测试物不是一次性的、目标没变所以无广播（Print String 能出，说明链路已通）。
- **验收**：M3 四条全过（靠近显示 / 离开消失 / 按下一定生效 / 不同物体文字不同）。
- **明天第一件事**：进入 M4（`ALY_MechanicBase` + `ALY_FirePillar` 火元素方碑）。
- **截图**：![M3 交互提示 UI](Images/M3_interact_prompt.jpg)

### 2026-10-16

- **今天做了**：M4 火元素方碑添加所有cpp相关文件，闭环完成 —— 项目第一个「完整机关闭环」（交互 → 状态改变 → 广播 → 表现更新）
- **今天做了**：`BP_LY_FirePillar`（BasePlate / Body / FireCore 三组件；火核 NoCollision）里把 `OnLitVisuals` 接成「火核显隐」；关卡蓝图搭「交互 2 号 → 翻转 1、3」的链式验证。
- **重大决策**：谜题规则**不能**监听 `OnLitChanged` —— 它是「结果」事件。方碑只保留 `SetLit` / `ToggleLit`，谜题规则留给未来单独的**谜题总控**（BP 或 C++）。
- **重大决策**：方碑 `Interact` 保留「点亮自己」；不做「可反复交互」（`CanInteract` 仍只放行 `Available`）。
- **重大决策**：验收④「亮/暗视觉区分」**只做火核显隐**，不切柱身材质；发光材质 + 点光留 M7/M9。
- **验收**：M4 四条全过（① 交互后状态切换 ② 状态变化广播给监听者 ③ 重复触发不出错 ④ 亮/暗视觉区分）。
- **明天第一件事**：进入 M5 · 旋转光桥（`ALY_RotatingBridge` + `ALY_LightPath`），核心难点 = 角度对齐判定（浮点别用 `==`）。
- **截图**：![M4 火方碑：走到方碑前出现「按 E 点燃」，两侧方碑已被点亮](Images/M4_firepillar_lit.jpg)

### 2026-10-26

- **今天做了**：M5 起步，C++ 写完 `ALY_LightPath`
- **今天做了**：建光桥材质 `M_LY_LightBridge` + 实例 `MI_LY_LightBridge`，单个标量 `Wipe` 驱动擦除，坐标用 `LocalPosition` 映射 0–1、不依赖 UV。
- **定稿（M5 逻辑）**：严格串行「当前朝向全收 → 旋转 → 新朝向全长」；近端=靠转盘一端，远端=远离转盘一端；新朝向的桥靠关卡里填的「朝向→桥清单」查表，运行时不做射线/Overlap 检测；每次固定 90°，没有「对齐完成」。
- **定稿（组件边界）**：光桥是独立 Actor，转盘 `ALY_RotatingBridge` 自身旋转、不加组件；转盘不可被玩家交互（`CanInteract=false`），控制按钮属于 M13 操控台；桥上不可交互，收回开始即关碰撞。
- **重大决策**：不做分段可见性，直接做最终版材质擦除（`Wipe` 0=全灭 / 1=全亮）；桥用一整根薄盒 + 本地坐标材质，暂时不用 SplineMesh，后续换模型只需改长度参数。
- **明天第一件事**：建 `BP_LY_LightPath`（动态材质实例 + Timeline 驱动 `Wipe` + `SetPlayRate`=Timeline 长度/Duration）→ 关卡临时按键验 Grow/Retract 与碰撞时机。
- **截图**：![M5 光桥材质 v1 实测](Images/M5_lightbridge_material.jpg)

### 2026-12-07

- **今天做了**：补齐 `BP_LY_LightPath` 表现层 —— BeginPlay 建动态材质实例；`TL_Wipe`（长 1s，Wipe 0→1）由 `SetPlayRate = 1/Duration` 驱动，生长 PlayFromStart、收回 ReverseFromEnd，Update 写 `Wipe` 标量。
- **验收**：生长 / 收回方向正确（近端先亮、远端先灭），碰撞「收回瞬间关、长完才开」，全过。
- **卡在哪 / 怎么解决**：碰撞全程都在 —— `Cube` 网格自带 BlockAll，和 `WalkableCollision` 叠在一起；把 `Cube` 设为 `NoCollision`，碰撞只由 Box 管。
- **卡在哪 / 怎么解决**：`Wipe = 0` 仍留一条淡带 —— 材质加总闸 `Gate = Saturate(Wipe * 100)`，同时乘到 Emissive 和 Opacity 上，残影消失。

### 2026-12-09

- **今天做了**：M5 旋转光桥逻辑层完成并验收 —— `ALY_RotatingBridge` 严格串行「当前朝向全收 → 盘转 90° → 新朝向全长」，朝向查表驱动（`BridgeSteps`），运行时不做任何几何检测。
- **今天做了**：新建 `BP_LY_RotatingBridge`（盘面占位网格、原点在盘心、NoCollision）；开局显隐由每根光桥的 `bStartShown` 决定，Wipe 由 BeginPlay 以 Duration=0 直接置 0/1。
- **今天做了**：旋转机位接口定为 `RotateStep(int32 Direction, ACameraActor* ShotCamera = nullptr)` —— 收回一开始切镜头（0.8s）、桥全长完进 Idle 才切回玩家（1.0s），切回混合播完才解锁输入；`ShotCamera` 留空 = 不切镜头、不锁输入。转盘不存默认机位，机位由操控台随命令传入（M13 约定，见 `03` 的 3.14.1）。
- **验收**：收回远端先灭 / 双向 90° 旋转 / 生长近端先亮 / 查表亮对桥 / 碰撞收回瞬间关长完才开 / 序列中重复触发被拒 / 镜头与输入锁时机正确 —— 全过。
- **卡在哪 / 怎么解决**：关于旋转时切换camara的方案，原本设想发信号带camara/找玩家最近的camara，最后定为给M13 操控台--BP_LY_ControlDesk上加一个ShotCamera变量，RotatingBridge的RotateStep函数只加一个ShotCamera变量即可。
- **截图**：![M5 旋转光桥实测：盘转过 90°，两根光桥分别对接两侧平台](Images/M5_rotatingbridge_rotate.jpg)

### 2026-12-15

- **今天做了**：M6a 记忆顺序谜题完成基础联调。复用 M4 火方碑，用启动开关和谜题总控串起三轮挑战。每轮依次演示 3、4、5 根方碑，点错或超时只重封当前轮，保留已完成轮次。
- **镜头与计时**：按 E 切到场景机位并锁定角色操作。演示结束、镜头切回玩家后才开始计时，三轮时限分别为 40、55、70 秒。
- **手感调整**：单根方碑演示时长改为 2 秒。前两轮答对后立即停表，亮灯保持 0.5 秒再统一熄灭，玩家能看清最后一根方碑点亮。第三轮成功后保持全亮。
- **验收**：UE 编译、PIE 基础流程及调整后的亮灯效果均通过。
- **下次开工**：制作方碑和宝箱共用的红色符文环。解封时转为金色，配合 Niagara 发光散开；重新封印时快速淡入。挑战 UI 待做。
- **截图**：![M6a 白盒实测，玩家靠近开关，屏幕提示「按 E 开始挑战」，前方排列五根方碑](Images/M6a_sequence_puzzle_start.png)

### 2026-12-16

- **封印特效**：完成 M6a 五根方碑的封印联调。用 Blender 制作环形网格，配上原创符文贴图。封印时红色符文缓慢旋转、明暗起伏。解封时符文转金、向外扩散，0.45 秒时触发 Niagara 放射光束和粒子。重新封印只用 0.5 秒淡入红色符文。
- **演示节奏**：按下开关到第一根方碑亮起共 2 秒（DataAsset 的 `DemonstrationStartDelay`）。前 1 秒切镜并解封，再留约 1 秒观察。UE 编译和 PIE 验收通过。
- **失败反馈**：点错后立即停表并锁定输入，让错点的方碑也亮 0.5 秒，再全部熄灭、重新封印。超时直接熄灭并封印。两种情况都保留已完成轮次。逻辑已写，待实测。
- **挑战 UI**：完成 `WBP_LY_SequencePuzzleHUD` 布局、贴图、横幅动画及开始和结束提示接线。挑战时顶部计时、左侧显示剩余次数和轮次，蓝色横幅提示目标。结算时只保留结果横幅，金底深棕字显示「挑战达成」，橙红底白字显示「挑战失败」。
- **下次开工**：从 7.4.2 开始，更新剩余点亮次数和 `MM:SS` 倒计时，最后 10 秒变红。随后绑定总控事件，联调成功、点错、超时和重试。

**五根方碑的红色符文封印**

![白盒场景中五根方碑各自带有红色符文环](Images/M6a_seal_ring.jpg)

**解封瞬间的金色光束与粒子**

![五个符文环同时转金，Niagara 光束向外放射](Images/M6a_seal_release.jpg)

**挑战界面（UMG 设计器预览）**

![第一轮界面，顶部倒计时、左侧点亮进度和蓝色目标横幅](Images/M6a_challenge_hud.png)

### 2026-12-25

- **M6a 挑战 UI 联调**：谜题总控已接入 `WBP_LY_SequencePuzzleHUD`。第一轮点亮一根方碑后，左侧显示还需点亮 2/3，顶部倒计时在剩余 10 秒时变红。
- **结算反馈**：PIE 中已看到两种结果。结算时隐藏倒计时和左侧进度，失败显示红底白字「挑战失败」，成功显示金底深棕字「挑战达成」。

**第一轮还需点亮两根方碑，倒计时进入最后 10 秒**

![第一轮挑战中，顶部红色倒计时为 00:10，左侧剩余点亮次数为 2/3](Images/M6a_hud_countdown.jpg)

**挑战失败，方碑重新封印**

![红色挑战失败横幅与方碑周围重新出现的符文环](Images/M6a_hud_failure.jpg)

**挑战达成，显示金色横幅**

![金色挑战达成横幅，计时和进度已隐藏](Images/M6a_hud_success.jpg)
