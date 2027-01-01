# 铭文光桥 V2

在 UE 5.5 打开 `/Game/Maps/TestMap/L_LY_LightBridge_V2`。出生点正前方是常规桥，左侧是短陡桥，右侧是长桥，三座都能从中央岛走到莲池。测试图只摆静态平台，便于查看形状和通行。

| 测试图中的 Actor | 水平跨度 | 高差 |
| --- | ---: | ---: |
| LightBridge_Rise | 14 m | 4.55 m |
| LightBridge_High | 12.4 m | 8.8 m |
| LightBridge_Long | 30.5 m | 12.55 m |

![从桥口看向莲池](LY_Bridge_POV.png)

## 摆放

1. 从 `/Game/Mechanics/LightPath/V2` 拖入 `BP_LY_LightPath_V2`。把原点贴在生长起点的桥口上沿。保持单位缩放、Pitch 和 Roll 为零。可旋转 Yaw。
2. 选中实例，拖动 **End Offset** 菱形手柄到另一端桥口，或填相对起点的局部坐标，单位为厘米。默认宽度 **Width Cm** 为 240。调整长度用手柄，缩放整个 Actor 会改变字距。
3. **End Ease** 从 0 到 1 调整两端放平的程度。**Arch Cm** 为额外中点拱高，负值下垂。平面投影保持直线。为控制坡度，陡桥会自动缩短过渡区并限制拱高。若高差超过水平跨度的 90%，建议增加跨度。
4. 拖动 **Preview Wipe** 检查单端擦除。0 完全隐藏，1 完全展开。运行时以 **Start Shown** 为准，调用继承的 **Retract** 和 **Grow In**，参数为秒。收回立即关闭碰撞，展开结束才按 **Walkable When Shown** 开启。切换转盘线路时，在 Bridge Steps 的 Paths 中换成相应的新实例，避免和旧桥叠放。

![擦除到剩余约一半](LY_Bridge_Wipe.png)

## 材质

`MI_LY_LightBridge_V2` 可调底纱透明度（Veil）、金边（Threads）、铭文（Glyphs）、云纹（Clouds）、亮度（Gain）、色彩（Gold、Core）、流光速度（Speed）、擦除边缘宽度（SoftEdge）和纹样周期（RepeatMetres）。每座桥独立创建动态材质，唯一控制显隐的参数是 **Wipe**。Actor 会覆盖材质实例里的 Wipe。

UV0 的 X 是归一化弧长，用于擦除。UV1 的 X 是沿桥面的米数，用于铺设纹样。两套 UV 的 Y 都为横向 0 到 1。直接将这个材质放在旧桥上无法获得相同效果。

`make_inscription.py` 用 Pillow 和 NumPy 绘制原创篆形装饰、卷云和波纹。运行后重新导入同目录的 PNG 即可。RGB 三通道依次是金线、云纹和铭文，设置 Masks、关闭 sRGB、X Clamp、Y Wrap。默认 9.6 米循环一次。

[常规桥侧面](LY_Bridge_Side.png) · [桥面纹样近景](LY_Bridge_Detail.png) · [短陡桥](LY_Bridge_High.png)

![长跨度侧视](LY_Bridge_Long.png)

## 验证范围

在独立测试图用项目角色逐桥跑过上、下坡。收桥和展开各用 1 秒，检查桥中点碰撞与 Wipe 数值。

`L_LY_Domain` 共 10 段 V2 光桥。编辑器显示全部桥，运行时按转盘方向接通。③开局连接⑩和⑪，⑤连接④和⑦，⑨开局连接④。三盘各顺时针转 90° 后，分别接通②和④、④和⑥、⑧和⑩。

④到⑨的光桥 `BP_LY_LightPath_V2_4_9` 从⑨号转盘向④号台伸出，水平跨度 30.5 m，落差 3.45 m。④号台的小圆台 `SM_StageAbove4_3` 接桥口 `SM_LY_BridgeLanding_4_9`。⑧号操控台控制⑨号转盘，Step 0 和 2 只接④，Step 1 和 3 同时接⑧和⑩。
