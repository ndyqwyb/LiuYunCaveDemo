# 宝箱指引

这里保留四张图标的 SVG 源文件和导入用 PNG。UE 贴图在 `/Game/Art/Textures/T_LY_Guide_*`，修改图案后用对应 PNG 重新导入。

## 编辑界面

在 `/Game/UI/HUD/WBP_LY_ChestGuide` 的 Designer 中调整 `Marker` 内的控件。保留控件名称和中心锚点，C++ 按名称绑定。

- `ChestIcon` 是常驻图标，`Diamond` 和 `Flash` 只用于首次出现。编辑 `AnimAppear` 可调整缩放、亮度和时长。
- `Arrow` 原图朝右。Canvas Slot 的 X 偏移决定箭头到图标中心的距离，运行时自动旋转。图标接近屏幕边缘时会先停止移动，目标移出画面后箭头才出现。
- 选中关卡里的 `BP_LY_ChestGuideManager`，在 Details 中调整切换缓冲、悬停高度、屏幕边距和单次淡入淡出时长。

## 关卡接入

1. 在需要指引的关卡中放置一个 `/Game/Puzzle/ChestGuide/BP_LY_ChestGuideManager`。它的位置不影响距离计算。误放多个时仅第一个配置有效并开始运行的实例生效。
2. 选中关卡实例，在 Details 中搜索 `Tracked Chests`，用吸管指定宝箱 1、2、3、5。宝箱 4 留在列表外。谜题总控的 `Reward Chests` 仍决定解封奖励，两份列表独立配置。
3. 保存关卡。Manager 在开局同步一次宝箱状态，随后通过解封和开启事件更新候选列表。无目标时暂停 Tick。系统按角色与宝箱原点之间的三维距离选择目标，无距离上限，也不检查遮挡。

解封后切回玩家镜头时检查出现动画。保留两个未开的奖励宝箱，走过等距点，确认新目标近 50 cm 时淡出旧图标、淡入新图标。依次开箱，确认最后一个奖励宝箱开启后指引消失。
