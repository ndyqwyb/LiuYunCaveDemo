# ⑪号终点岛 · C 版

![主体和高台拼装实模](LY_ExitIsland_Assembly.png)

[C 版概念图](Concepts/LY_ExitIsland_C.png) · [主体实模](SM_LY_ExitIsland.png) · [楼梯高台实模](SM_LY_ExitDais.png)

UE 目录为 `/Game/Art/Architecture/ExitIsland`。两个静态网格共用岛中心轴心，在 Blender 里可按集合分别调整铺地、镶嵌、池岸、阶石和碰撞体。Blender 源文件已打包贴图。

| 模型 | 结构 | 源文件 |
| --- | --- | --- |
| SM_LY_ExitIsland | 主盘直径 18 m，厚 2 m。中央偏前布置八瓣莲纹，面朝终点时右侧为浅池 | [Blender](SM_LY_ExitIsland.blend) · [FBX](SM_LY_ExitIsland.fbx) |
| SM_LY_ExitDais | 14 级，每级高 18 cm、进深 36 cm，净宽由 5.76 m 收至 5.04 m。平台最宽 10.72 m，纵深 4.91 m | [Blender](SM_LY_ExitDais.blend) · [FBX](SM_LY_ExitDais.fbx) |

## 装配参考

`L_LY_Domain` 的 `Stage11_End` 文件夹里，`SM_Stage11` 已换成岛主体，`SM_LY_ExitDais_11` 为楼梯高台。两者共用位置 (1650, 3600, 1200)，均为零旋转、(1, 1, 1) 缩放。保留现有 `SM_StageAbove11` 和 `SM_LY_BridgeLanding_3_11`。楼梯沿 UE +X 上行。

| 定位点 | UE 局部坐标，单位 cm | Domain 世界坐标，单位 cm |
| --- | --- | --- |
| 前庭莲纹中心 | (−360, 0, 100) | (1290, 3600, 1300) |
| 第一级前沿的地面 | (−25, 0, 100) | (1625, 3600, 1300) |
| 梯顶平台前沿 | (479, 0, 352) | (2129, 3600, 1552) |
| 建议的门洞中心落点 | (680, 0, 352) | (2330, 3600, 1552) |
| 楼梯脚两侧灯座 | (−92.5, ±336, 119) | (1557.5, 3264 / 3936, 1319) |

门框、门扇和机关留作独立组件。灯座上方的石灯、云纹石雕、树、残柱和岛下岩石留待场景布置。

## 材质与碰撞

石材复用控制岛的 `M_LY_ControlStone`。池底、水面和睡莲分别复用转盘的 `MI_LY_PoolFloor`、`MI_LY_Water_Pool` 和 `M_LY_PoolStone`。主体 76 个 UCX，高台 21 个 UCX，均使用简单碰撞。浅池水面局部 Z 85，池底中央 Z 37，水下坡面升至 Z 72，距岸面 28 cm。水面和睡莲不参与碰撞。

## UE 试装记录

[整体视图](LY_ExitIsland_UE.png) · [楼梯近景](LY_ExitDais_UE.png)

在临时区域按正式相对位置拼接现有小圆台、桥口、主体和楼梯高台。项目角色完成 18 次单向试走，覆盖楼梯中线及左右两侧、四个方向进出浅池、小圆台与前庭衔接，以及小圆台到预留门位的往返。各路线均未进入下落状态。池心静止时左右前脚掌骨骼分别高出池底约 1.7 和 1.5 cm。

正式替换后重新加载 Domain，使用项目角色往返测试③号转盘经光桥到⑪号梯顶、池底到前庭、楼梯右侧上下共 6 次，均顺利通过，全程未进入下落状态。
