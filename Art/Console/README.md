# 青玉流云 · 操控台

旋转桥操控台与顺序挑战开关可以共用 `SM_LY_Console`。底座、石体、玉环和中心符印固定在一起。转动由目标桥执行，操控台解锁时切换材质实例。

![操控台正面和背面，右图缩小展示](LY_Console_Preview.jpg)

## 关卡装配

把 `/Game/Mechanics/RotatingBridge/BP_LY_BridgeConsole` 放到固定岛。选中场景实例，在 Details 中搜索下表的字段。每台各自绑定一个 `CameraActor` 到 `Shot Camera`，让画面能覆盖转盘和两侧光桥。留空时只转桥，不切镜或锁输入。

| 岛屿 | Target Bridge | 解锁来源 |
|---|---|---|
| ② | ③号盘 | M6c 教学谜题总控的 PuzzleRewards |
| ④ | ⑤号盘 | 初始可用 |
| ⑧ | ⑨号盘 | 初始可用 |
| ⑩ | ③号盘 | M6b 环形谜题总控的 PuzzleRewards |

### ②号岛教学谜题

放置 `/Game/Puzzle/TutorialPuzzle/BP_LY_TutorialPuzzleManager`。在总控实例的 Tutorial Pillar 中指定一根独立的教学方碑，方碑使用 Available，关闭 Start Lit 和 Start Sealed。选中总控的 PuzzleRewards 组件，将 Reward Console 指向②号岛操控台。不要与⑩号岛共用同一台操控台，两台可以控制同一个③号盘。

在 PuzzleRewards 的 Reward Camera 中指定拍摄教学操控台的 CameraActor。点亮指定方碑后，先切入奖励镜头，到位后解封操控台，停留后切回玩家。Reward Blend Time 默认切入、切回各 0.8 秒，Reward Hold Time 默认停留 2 秒。未绑定相机时立即解锁。教学谜题不解锁宝箱，不自动转桥。玩家瞄准操控台并按 E 确认旋转后，才使用操控台的 Shot Camera。

### ⑩号岛环形谜题

在⑩号岛的环形谜题总控实例上选择 PuzzleRewards，将 Reward Chests[0] 指向宝箱 5（初始 Dormant），Reward Console 指向⑩号岛操控台，Reward Camera 指向同时拍到两者的 CameraActor。奖励组件开局自动锁定操控台。旧版操控台上的 Unlock Ring 已移除，需要在总控上重新绑定。

全亮后先切到奖励镜头，到位时同时解封宝箱和操控台。Reward Blend Time 默认切入、切回各 0.8 秒，Reward Hold Time 默认停留 2 秒。未填相机时直接解封。操控台上的 Shot Camera 仅用于玩家操作转桥。

### 封印环

打开 `BP_LY_BridgeConsole`，选中继承的 `Seal` 子 Actor 组件，将 Child Actor Class 设为 `/Game/Mechanics/Seal/BP_LY_Seal`。相对位置默认是 (0, 0, 55) cm，按模型调整高度和缩放。保留组件的可见性，运行时由操控台同步封印状态。

开局处于 Dormant 的操控台直接显示红环。解锁时，操控台恢复发光材质和交互，并播放解封特效。已解锁的操控台不会因为桥正在旋转而重新封印。

瞄准后滚轮循环选择，E 确认。默认第一项为逆时针，第二项为顺时针。角度读取目标桥的 Step Angle。切镜时长随实际收桥、旋转和伸桥进度变化。镜头切入和切回的混合时间在目标桥上设置。

## 模型

- Blender 4.5 源文件已内嵌两张 2048 × 2048 贴图。材质中的 `CoreGlow` 乘数可调节中心菱形的亮度，设为 0 可预览无自发光状态。
- 单个静态网格，15,904 个三角面，一个材质槽。宽 112.2、深 105.6、高 139.5 厘米。轴心位于底座下表面中心。Blender 正面朝 −Y。
- FBX 导入 UE 时保持缩放 1、默认坐标转换，关闭 Force Front XAxis。按宝箱相同的导入配置，正面朝 +Y。保留导入法线和 UV，UV0 采样分区贴图，UV1 供光照贴图使用。
- FBX 只导入网格，关闭自动创建材质和导入纹理。模型无自定义碰撞，若由蓝图添加阻挡和交互检测盒，可关闭网格碰撞。

## UE 5.5 资产

资产已导入 `/Game/Art/Props/Console`。网格 `SM_LY_Console` 的第 0 个材质槽默认使用已解锁实例 `MI_LY_Console`。两份实例都继承自不透明、默认光照的 `M_LY_Console`。

| 材质实例 | CoreGlow | 表现 |
| --- | --- | --- |
| MI_LY_Console_Locked | 0 | 晶石切换到 LockedColor，关闭自发光 |
| MI_LY_Console | 3 | 晶石保留原色，发出暖金色光 |

| 贴图 | 导入设置 | 用法 |
| --- | --- | --- |
| T_LY_Console_BaseColor | sRGB 开，Default | RGB → Base Color |
| T_LY_Console_ERM | sRGB 关，Masks | R 为中心符印发光遮罩，G → Roughness，B → Metallic |

材质将 ERM 的 R 通道乘以 `CoreColor` 和 `CoreGlow`，输出到 Emissive Color。默认暖金色为 (1, 0.365, 0.027)。需要平滑解锁时，在蓝图中为第 0 个材质槽创建动态材质实例，将 `CoreGlow` 从 0 调至 3。在 0～1 区间会同时恢复晶石底色，其余石体、玉环和云纹保持原色。
