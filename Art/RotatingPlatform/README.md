# 水池转盘 · 青玉莲池

## 90° 转盘 · ⑤

[Blender 源文件](SM_LY_RotatingPlatform_90.blend) · [合并网格 FBX](SM_LY_RotatingPlatform_90.fbx) · [Blender 实模渲染](LY_Platform_90_Preview.png)

![UE 5.5 直角转盘](LY_Platform_90_UE.png)

UE 资产位于 `/Game/Art/Architecture/RotatingPlatform/SM_LY_RotatingPlatform_90`。按 L_LY_Domain 的 SM_Stage5 白盒对齐，中心为 (−3600, 10800, −50)，初始旋转为零，缩放为 (1, 1, 1)。正式组装时移除对应的白盒圆柱、圆台和两段石路占位，用一个可移动网格随转盘 Actor 绕 Z 轴旋转。光桥独立摆放。以下坐标单位均为厘米。

| 相对初始 Yaw | 对应路线 | 两个桥口中心的世界坐标 |
| --- | --- | --- |
| 0° | ④ ↔ ⑤ ↔ ⑦ | (−3600, 9900, 75) 和 (−4500, 10800, 75) |
| +90° | ④ ↔ ⑤ ↔ ⑥ | (−3600, 9900, 75) 和 (−2700, 10800, 75) |

盘体直径 1800，中央莲台直径 800，石路各长 600、宽 260。桥口局部坐标为 (−900, 0, 125) 和 (0, −900, 125)。两处溢水口位于 +X 和 +Y。水面 Z 100，池底 Z 40，石路内外侧均有水下斜坡。模型共 51,410 个三角面，导入时保留 76 个 UCX 凸体，并使用 **Use Simple Collision As Complex**，让脚部 IK 命中铺石。

两版共用 M_LY_PoolStone、MI_LY_Water_Pool 和池底父材质 M_LY_PoolFloor。父材质的 Paving 参数默认沿用直通版贴图。90° 版的 PoolPaving 槽指定 MI_LY_PoolFloor_90，使用 T_LY_Pool_Paving_90 让池底阴影与两段石路对齐。

在 L_LY_Domain 的临时副本中替换⑤号白盒，用 BP_LY_PlayerCharacter 验证了 30 段路线。原尺寸初始方向步行、转 +90° 后跑步和半尺寸初始方向跑步各 10 段。覆盖两条石路的内外侧上岸、下水、从水池返回中央莲台以及沿桥口到盘心的通行。四个朝向都已检查桥面、灯座和池底的简单及复杂碰撞。未接入正式地图或操控台。

## 180° 转盘 · ③ 和 ⑨

[概念 C](Concepts/LY_Platform_180_C.png) · [Blender 源文件](SM_LY_RotatingPlatform_180.blend) · [合并网格 FBX](SM_LY_RotatingPlatform_180.fbx)

![UE 5.5 转盘浅水与桥面](LY_Platform_180_UE.png)

[Blender 实模渲染](LY_Platform_180_Preview.png)

### 尺寸和轴心

在 UE 5.5 中读取 L_LY_Domain 和 L_LY_Blockout，两图的对应白盒数据一致。下表单位均为厘米。原点与 SM_Stage3、SM_Stage9 的白盒圆柱中心重合。模型的直通方向为局部 X，缩放用 (1, 1, 1)。

| 部位 | 白盒尺寸 | 模型局部位置 |
| --- | --- | --- |
| 池体 | 直径 1800，厚 200 | Z −100 至 100 |
| 中心圆台 | 直径 800 | 行走面 Z 125 |
| 两侧石路 | 每段 600 × 260，内侧与圆台重合 100 | X ±300 到 ±900，行走面 Z 125 |
| 对接光桥 | 宽 240 | 桥口中心 (±900, 0, 125) |

| 关卡实例 | 白盒中心 | 石路顶面 | 对接方向 |
| --- | --- | --- | --- |
| ③ | (−3600, 3600, −50) | Z 75 | 初始沿 X，转 90° 后沿 Y 接②④ |
| ⑨ | (−8850, 7200, 750) | Z 875 | 初始沿 X，转 90° 后沿 Y 接⑧⑩ |

### UE 组装

内容浏览器打开 /Game/Art/Architecture/RotatingPlatform/SM_LY_RotatingPlatform_180。按名称匹配三个材质槽，重新导入时保留原有材质分配。

| 材质槽 | 资产 | 控制项 |
| --- | --- | --- |
| PoolStone | M_LY_PoolStone | 石材图集 T_LY_Pool_Stone 配合 T_LY_Pool_MRE，RGB 分别存储金属度、粗糙度和灯光自发光遮罩 |
| PoolWater | MI_LY_Water_Pool | 半透明水面，双层动态法线、深度渐变、菲涅耳反射与折射。RippleStrength 管波纹，WaveHeightCm 管波高，默认 0.48 cm。ShallowOpacity 和 DeepOpacity 控制透明度 |
| PoolPaving | MI_LY_PoolFloor | T_LY_Pool_Paving 环形铺石与双向平移的 T_LY_Pool_Current 焦散。用 TileTint、SunCaustics 和 CausticStrength 调节底色和光斑 |

静水面局部 Z 100，池底平铺石和行走碰撞都在 Z 40，原尺寸水深 60 cm。靠近直桥、中央圆台和外沿时，水下铺石沿坡面升到 Z 92.5、93 和 92。最后一级高约 32 cm，低于角色的 45 cm 最大跨步高度。坡面和碰撞共用同一组顶点。水面和浮叶不阻挡角色，也不触发游泳或减速。两侧留有溢水口，动态落水和底部岩石留待后续布景。

组装时使用原点、零相对旋转、单位缩放的可移动网格。光桥独立摆放。旧的白盒圆柱和桥面占位不能与成品叠放。180° 指两条路的夹角，单次操作仍为 90°。

白盒斜桥在盘缘处的顶面低于石路。按原桥体变换计算，③接⑩⑪低 7.31 cm，③接②④及⑨接⑧⑩低 9.86 cm。正式摆放光桥时，可把光桥靠转盘端的上表面对准上述桥口坐标，复核两个方向的行走与收放。

### 制作与验证

Blender 4.5 的 01 至 06 集合保留分件，07 保存简单碰撞，08 仅供预览。源文件内嵌五张贴图。导出网格为 51,400 个三角面。UE 导入使用厘米，保留法线和切线，禁用 Force Front XAxis、自动碰撞和自动创建材质。保留 73 个 UCX 凸体，包括池底、缓坡、盘心、通道、池沿和灯座。

静态网格的 Collision Complexity 设为 **Use Simple Collision As Complex**。移动胶囊和脚部 IK 的复杂检测都使用 UCX。重新导入后，分别用简单和复杂射线检查局部坐标 (560, 360) 处的池底，两者应命中 Z 40。若复杂检测命中 Z 100，脚部会被水面抬起。

在 L_LY_Domain 内存副本的③临时替换白盒，使用 BP_LY_PlayerCharacter 进行 PIE 测试。原尺寸和等比缩放 0.5 各验证了 21 段行走路线，包括从直桥两侧及中央圆台入水、直接上岸和连续折返。步行 260 cm/s、跑步 500 cm/s，均未跳跃、腾空或进入游泳状态。未改人物移动参数、转盘蓝图或地图文件。
