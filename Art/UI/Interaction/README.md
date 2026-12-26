# 交互提示的编辑位置

## 提示文字

选中关卡中的机关，在 Details 搜索 `Prompt`。也可以在对应蓝图的 Class Defaults 中设置默认值。`Interaction Mode` 由 C++ 子类决定，编辑器只读。

| 模式 | 编辑字段 | 用途 |
|---|---|---|
| Single（单选） | Interact Prompt | 方碑、宝箱、挑战按钮等沿用原有提示 |
| Double（双选） | Upper Prompt | 操控台上方选项，逆时针旋转 |
| Double（双选） | Lower Prompt | 操控台下方选项，顺时针旋转 |

操控台默认显示 `逆时针旋转 90°` 和 `顺时针旋转 90°`。两行都是纯文字，留空时使用对应方向的默认文案。修改文案不会改变旋转方向或角度。如果调整桥的 Step Angle，需要手动更新文案。

## 外观

- 在 UE 的 `Content/UI/HUD/WBP_LY_InteractOptions` 中调整双行布局。Designer 里拖动 `OptionTop`、`OptionBottom` 和 `ScrollHint`。前两项都是 `WBP_LY_InteractPrompt` 实例。保留这三个控件名，C++ 通过名称绑定它们。
- 在 Class Defaults 中搜索 `Preview Selection`，0 预览上行选中，1 预览下行选中。预览文案只在设计时使用，运行时由交互物提供。
- 在 `Content/UI/HUD/WBP_LY_InteractPrompt` 统一调整单行和双行的灰框、文字与 E 键。保留 `PromptRoot`、`PromptText`、`KeyCapBg`。单行的淡入淡出动画不应用于双行。
- 滚轮图标位于 `Content/Art/Textures/T_LY_UI_ScrollHint`。本目录的 SVG 是矢量源文件，PNG 是 UE 导入源。直接替换图标时也可在 `ScrollHint → Brush → Image` 指定其他贴图。

## 动画和交互事件

- 在 `WBP_LY_InteractOptions` 中编辑整体的 `FadeIn`、`FadeOut`。首次显示时淡入，滚轮切换只更新选中行。移开镜头时淡出，淡出结束后隐藏。直接切到普通交互物时立即让位给单行提示。
- 玩家收到 `OnInteractPerformed` 后调用多选蓝图中的无参函数 `PlayKeyPulse`。该函数同时通知上下两行播放 `WBP_LY_InteractPrompt` 的 `PulseKey`，只有选中的键帽可见。交互成功后如果目标消失，等按键动画完成再淡出。
- 可以在 UMG 中修改关键帧和时长。保留上述函数和动画名称，避免影响 C++ 绑定。
