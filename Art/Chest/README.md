# 流云玉匣 · UE 5.5 装配

`SM_LY_Chest.blend` 已内嵌两张贴图，场景中只有箱体和箱盖。箱盖的原点位于后铰链。Blender 中选中箱盖后依次按 `R`、`X`、`-100`、回车即可预览打开效果，`Alt + R` 复位。预览图中的灯光仅用于展示。

## 导入

1. 将 `SM_LY_ChestBody.fbx` 和 `SM_LY_ChestLid.fbx` 分别导入为 Static Mesh。保持默认坐标转换，关闭 Force Front XAxis，不额外旋转，缩放为 1。保留导入法线和两套 UV。UV0 使用共享材质分区，UV1 用于光照贴图。
2. 跳过自动创建材质和贴图，另行导入两张 PNG。给两个网格的第 0 个材质槽都指定同一个 `M_LY_Chest`。
3. 若用蓝图的 Box Collision 处理交互和阻挡，关闭两个网格的碰撞，避免箱盖转动时推挤玩家。

| 贴图 | 设置 | 材质输入 |
| --- | --- | --- |
| T_LY_Chest_BaseColor | sRGB 开，Default | RGB → Base Color |
| T_LY_Chest_ORM | sRGB 关，Masks | G → Roughness，B → Metallic。R 预留为全白，无需接线 |

## 蓝图装配

默认导入后箱体正面朝 +Y，原点在底部中央。箱盖直接挂在箱体下，两个组件的 Scale 均为 (1, 1, 1)。

| 组件 | 相对位置（厘米） | 相对旋转 |
| --- | --- | --- |
| SM_LY_ChestBody | (0, 0, 0) | (0, 0, 0) |
| SM_LY_ChestLid | (0, -40.5, 66) | 关闭时为零，打开时 X / Roll = -100° |

需要转向时一起旋转父组件。箱盖设置为 Movable，Timeline 输出开启角度的负值接 Make Rotator 的 X (Roll)，其余为零，交给箱盖的 Set Relative Rotation。开到 100° 时，箱盖会向后越过铰链，摆放时建议在宝箱后留出 50 厘米净空。

闭合尺寸约 130 × 85 × 95 厘米。箱体 28,524 三角面，箱盖 14,724 三角面。两个 FBX 均以各自的轴心为原点单独导出。若重新导出箱盖，应在副本上解除父级并将箱盖移到世界原点，保留网格相对铰链的位置。
