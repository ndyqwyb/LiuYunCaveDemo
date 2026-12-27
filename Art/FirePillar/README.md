# M4.5 · 悬莲焰台

按[方案 C](../../Docs/Images/M4_5_FirePillar_Concept_C.png)制作。鼓身四面都有火纹，莲心使用多层 Niagara 粒子火焰，顶部省去菱形火种。

![Blender 第 50 帧，左侧熄灭，右侧点亮](LY_FirePillar_Preview.png)

## Blender 4.5

当前青玉版的可编辑源文件为 `Studies/LY_Lotus_Celadon.blend`。根目录的 `SM_LY_FirePillar.blend` 和上图为早期版本。以下场景说明适用于早期版本。

- **01 | Fire Pillar - Export** 为干净的装配模型。三个网格相互独立，物体缩放均为 1。选中鼓身或莲座按 G、Z 即可独立升降。两张贴图已内嵌。
- **02 | Levitation - Preview** 共 120 帧，30 fps。左侧一直熄灭，右侧第 10 帧开始点亮，第 18 帧升到位，第 50 帧为预览图姿态，第 106 帧开始回落。按空格检查升降。查看火焰请用 Cycles 渲染模式或 F12。体积火焰、灯光、地面、动画都留在预览场景。预览中的石件与导出场景共享网格数据，编辑网格会同步。

## UE 5.5 已装配

![UE 测试关卡中的青玉方碑与莲心火焰](../../Docs/Images/M4_5_FirePillar_LotusWick.png)

在内容浏览器中打开 `/Game/Mechanics/FirePillar`。方碑沿用 `BP_LY_FirePillar`，模型和贴图在 `/Game/Art/Props/FirePillar`。蓝图的 `OnLitVisuals` 控制特效、浮动和发光，`OnSealedVisuals` 保留原有封印环。

| 调整内容 | 在 UE 编辑器中打开 |
| --- | --- |
| 升降与亮灭 | 方碑蓝图的 `TL_Lift`，长 0.25 秒。点亮正放，熄灭从当前位置倒放。右侧两个 Lerp (Vector) 的 A 值为静止位置，加法节点中的常量为浮动中心 |
| 过渡曲线 | `Curves/C_LY_FirePillar_LiftAlpha` 从 0 到 1，`Curves/C_LY_FirePillar_Glow` 从 0 到 2.35 |
| 悬浮 | `TL_Hover` 循环 2.133 秒。编辑 `Curves/C_LY_FirePillar_DrumOffset` 和 `Curves/C_LY_FirePillar_LotusOffset` 的 Z 通道，数值单位为厘米。若更改周期，同时调整两条曲线的末帧和 Timeline 长度 |
| 石材 | `M_LY_FirePillar` 与 `MI_LY_FirePillar`。实例的 CoreColor 控制发光色，运行时 CoreGlow 由曲线覆盖，各座方碑独立 |
| 火焰 | `NS_LY_LotusWick` 使用主焰、外焰、火芯、火星和辉光五层。调整 Fire_Outer 的 Shape Location 控制底部覆盖范围。各层亮度由 `MI_LY_Wick*` 中的 Heat 控制。序列贴图为 `/Game/Art/Props/Fire/T_LY_Fire_SubUV`。 |

## 分件与重新导入

三个 FBX 单独导入为静态网格。按项目操控台的设置使用厘米、缩放 1、保留法线，关闭 Force Front XAxis 和自动创建材质。每件一个材质槽，UV0 为共用分区贴图，UV1 为第二套展开。重新导出时将各自的副本移至世界原点。

将三个组件挂到同一个单位缩放根节点，X、Y 和相对旋转均为 0。下表的 Z 是三个轴心相对根节点的位置，单位 cm。

| 网格 | 轴心 | 熄灭 Z | 点亮 Z | 预览浮动幅度 | 三角面 |
| --- | --- | ---: | ---: | ---: | ---: |
| SM_LY_FirePillarBase | 底面中心 | 0 | 0 | 固定 | 10,000 |
| SM_LY_FirePillarDrum | 鼓身中心 | 80 | 86 | ±0.85 | 11,996 |
| SM_LY_FirePillarLotus | 莲座底面中心 | 111 | 125 | ±1.8 | 13,896 |

最宽处约 146.4 cm。熄灭时石件总高 171.6 cm，层间各留 3 cm。亮态中位高度 185.6 cm，层间分别留 9 和 11 cm。鼓身和莲座均设置为 Movable，分别驱动相对位置。若将莲座挂在鼓身下，上表的位移会叠加。

- `T_LY_FirePillar_BaseColor` 打开 sRGB，接 Base Color。`T_LY_FirePillar_ERM` 关闭 sRGB，使用 Masks，R 为发光遮罩，G 为粗糙度，B 为金属度。两张均为 2048²。
- 共用材质，按方碑实例独立控制发光。Blender 预览的 `CoreGlow` 熄灭为 0，点燃峰值为 3.8，常亮为 2.35。UE 需要按关卡曝光调节。
- Niagara 火焰挂在莲座下，局部位置为 (0, 0, 50) cm。固定的 PillarCollision 碰撞盒承接交互射线与角色阻挡，移动石件关闭碰撞。

在临时工程以 UE 游戏模式运行 ThirdPersonMap，检查 12 座既有方碑的模型，另生成两座做亮灭、打断、回落、封印和 Visibility 射线测试。对照用的平台、镜头和两座方碑没有写回关卡。
