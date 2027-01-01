# ⑥号岛 · 三轮挑战

![Blender 拼装实模](LY_ChallengeIsland_Assembly.png)

[设计参考 A](Concepts/LY_ChallengeIsland_A.png) · [UE 试装](LY_ChallengeIsland_UE.png) · [楼梯近景](LY_ChallengeDais_UE.png)

两个网格位于 `/Game/Art/Architecture/ChallengeIsland`。入口沿用现有小圆台和光桥接口。高台只在从入口望去的左侧留有一段楼梯，右侧沿池岸通行。宝箱、开关、灯笼和五座方碑独立摆放。

| 模型 | 规格 | 源文件 |
| --- | --- | --- |
| [SM_LY_ChallengeIsland](SM_LY_ChallengeIsland.png) | 直径 18 m，池口直径 7.2 m，含池底、水面和睡莲 | [Blender](SM_LY_ChallengeIsland.blend) · [FBX](SM_LY_ChallengeIsland.fbx) |
| [SM_LY_ChallengeDais](SM_LY_ChallengeDais.png) | 台面直径 6.8 m，高差 2 m，单侧楼梯净宽 2.4 m，10 级，每级高 20 cm、深 38 cm | [Blender](SM_LY_ChallengeDais.blend) · [FBX](SM_LY_ChallengeDais.fbx) |

在 Blender 里，踏步、梯边、台座、铺地、碰撞体分别保存在集合中。UE 里楼梯和高台共用一个静态网格，轴心在上层圆台中心下方 100 cm。

## 装配参考

下表坐标使用 Domain 的世界坐标，单位为 cm。两个网格均为零旋转，缩放 (1, 1, 1)。

| 原场景对象 | 目标网格 | 位置 XYZ | 面层高度 |
| --- | --- | --- | --- |
| SM_Stage6 | SM_LY_ChallengeIsland | (−160, 10800, 825) | 925 |
| SM_StageAbove6_2 | SM_LY_ChallengeDais | (442.01, 10800, 1025) | 1125 |

替换时清空白盒材质覆盖，并移除同一文件夹中旧的 BSP 楼梯 `Stairs`，避免双重碰撞。保留 `SM_StageAbove6_1` 和 `SM_LY_BridgeLanding_5_6`。高台半径比白盒增加 40 cm，朝岛外的一侧稍微挑出主盘。

## 材质与通行

主盘沿用控制岛的 `M_LY_ControlStone` 和转盘的 `MI_LY_PoolFloor`、`MI_LY_Water_Pool`、`M_LY_PoolStone`，高台沿用 `M_LY_ControlStone`。水面基准 Z 为 910，池底中央 Z 为 855，岸边水下缓坡抬至 Z 897。水面和睡莲无碰撞，角色沿池底行走。两个网格都使用 `Use Simple Collision As Complex`。

## 试走记录

在临时区域按 Domain 的相对坐标复制了入口、机关和宝箱占位。使用项目角色完成 18 次单向测试，包括中线和两侧上下楼梯、五个方向进出水池，以及从入口圆台往返主盘。全程没有进入下落状态。池心处前脚掌骨骼约在池底上方 1.5 至 1.7 cm。试装没有保存到正式地图。
