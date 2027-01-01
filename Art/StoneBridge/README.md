# ①–② 岛固定石桥 · C 版

![青石与古树根实模](SM_LY_StoneBridge.png)

[C 版概念图](Concepts/LY_StoneBridge_C.png) · [Blender 源文件](SM_LY_StoneBridge.blend) · [FBX](SM_LY_StoneBridge.fbx) · [UE 场景](LY_StoneBridge_UE.png) · [上桥视角](LY_StoneBridge_Approach.png)

UE 资产目录为 `/Game/Art/Architecture/StoneBridge`。静态网格 `SM_LY_StoneBridge` 按名称绑定三个材质槽。

| 材质槽 | UE 材质 | 使用部位 |
| --- | --- | --- |
| BridgePaving | `/Game/Art/Architecture/StoneBridge/MI_LY_StoneBridge_Paving` | 青石铺面，继承圆台石材。单独调整 `StoneValue` 可补偿斜坡受光差异 |
| ControlStone | `/Game/Art/Architecture/ControlIsland/M_LY_ControlStone` | 与圆台共用的白玉边、金线、回纹和莲瓣 |
| StoneBridge | `/Game/Art/Architecture/StoneBridge/M_LY_StoneBridge` | 桥底树根、穿缝细根、苔藓 |

Blender 源文件已打包贴图，铺路石、收边和镶嵌、树根、植被和碰撞分集合编辑。导出时只合并可见模型，另选三个 UCX 碰撞体。桥头按圆台二十边形外轮廓收口。

## Domain 摆放参数

以两座圆台的中心连线为桥轴。轴心在桥正中下方，Z 与①号岛台面齐平，沿局部 +X 上坡。以下尺寸单位为厘米。

| 项目 | 数值 |
| --- | --- |
| 世界位置 | (−4800, 0, 300) |
| 旋转与缩放 | (0, 0, 0) 与 (1, 1, 1) |
| 斜坡两端的局部坐标 | (−300, 0, 0) 到 (300, 0, 200) |
| 坡面水平净跨与高差 | 600 与 200，约 18.4° |
| 通行宽度 | 240，局部 Y 在 −120 到 120 之间 |
| 桥头搭接 | 各 20，碰撞总水平长度 640 |

`L_LY_Domain` 的 `Stage1_Entrance` 文件夹中，原有的 `SM_StoneBridge1/2` 已换用 `SM_LY_StoneBridge`，组件沿用网格材质，碰撞使用 BlockAll。行走由独立斜坡和两端短平面承载，外伸的树根和碎石只作装饰。
