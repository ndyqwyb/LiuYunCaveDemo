# 进度看板 Progress

## 里程碑

- [x] M0 环境地基
- [x] M1 玩家手感
- [x] M2 白盒关卡
- [x] M3 交互系统
- [x] M4 火方碑
- [x] M4.5 青玉方碑、莲心火焰与悬浮表现
- [x] M5 旋转平台与伸缩光桥
- [x] M6 方碑谜题、操控台、宝箱奖励与指引
- [x] M7 双向风场、角色动画与关卡流程（测试关卡）
- [ ] **M8 全流程组装** ← 下一步，在 `L_LY_Domain` 串联 11 个浮空节点
- [ ] M9 美术替换
- [ ] M10 UI / 音频 / 演出
- [ ] M11 测试 / 优化 / 打包

## M7 完成情况

| 子项 | 已实现 |
| --- | --- |
| M7a 双向风场 | 上升与悬停、六秒循环漂浮动画、移动压身与围巾飘动 |
| M7b 关卡总控 | 测试图配置 8 项子任务，支持主线与宝箱双指引、PIE 指定起始任务 |
| M7c 坠落重生 | 按当前任务选择重生点，中断挑战或镜头后恢复操作 |
| M7d 终点门与结算 | 五箱开齐解除阻挡，玩家进门后显示通关文字 |
| M7e 风场激活 | 指定宝箱全部开启后立即产生升力，气流默认用 1.5 秒淡入 |

在测试关卡 `ThirdPersonMap` 中完成联调。五项自动化测试均通过，覆盖总控生命周期、宝箱、子任务、终点门和风场往返。详细记录见 [12 月 27 日](DevLog.md#2026-12-27) 和 [12 月 28 日](DevLog.md#2026-12-28) 的开发日志。

## M8 待验收

- [ ] 按[关卡设计草图](Images/关卡设计草图.png)组装正式路线，配置各段任务、指引目标和安全重生点。
- [ ] 将正式关卡的风场绑定宝箱 1～4，终点门绑定宝箱 1～5，验证提前开启宝箱 4 的路线。
- [ ] 从出生点完整走到终点，沿途验证坠落重生、漏箱补开和进门结算。

## 里程碑截图

| 里程碑 | 开发截图 |
| --- | --- |
| M2 | [关卡白盒](Images/M2_blockout_final.png) · [透视视角](Images/M2_blockout_persp.png) |
| M3 | [交互提示](Images/M3_interact_prompt.jpg) · [交互成功](Images/M3_interact_success.jpg) |
| M4 / M4.5 | [火方碑点亮](Images/M4_firepillar_lit.jpg) · [青玉莲座与莲心火焰](Images/M4_5_FirePillar_LotusWick.png) |
| M5 | [光桥材质](Images/M5_lightbridge_material.jpg) · [平台旋转](Images/M5_rotatingbridge_rotate.jpg) |
| M6 | [顺序挑战](Images/M6a_challenge_hud.png) · [操控台](Images/M6_console_options.png) · [宝箱指引](Images/M6_guide_offscreen.png) |
| M7 | [漂浮姿势三视图](Images/M7a_WindFloat_ThreeViews.png) · [关卡总控与子任务调试](Images/M7b_GameFlow_Test03.jpg) |
