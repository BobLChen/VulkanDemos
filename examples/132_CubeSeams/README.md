# 132 立方体贴图接缝

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Cube.frag](../assets/shaders/132_CubeSeams/Cube.frag)

同一张六面贴图绑定两种线性采样器，第二个采样器禁止跨面过滤。通过 NVX 接口查询两组图像视图和采样器的句柄并比较。

![132_CubeSeams · Windows · NVIDIA GeForce RTX 4080 · `Seamless`](../../preview/132_CubeSeams.png)

Windows · NVIDIA GeForce RTX 4080 · `Seamless`

## 工作原理

立方贴图按方向选面，线性过滤的取样范围却可能跨过面边界。把六个面各填成不同的纯色，就能排除面内纹理的影响。两种采样方式在面内部应一致，靠近接缝时才分开。把差值放大后，接缝的位置和受影响范围就容易辨认。

**设备准备**　启用 `nonSeamlessCubeMap` 后，再到采样器创建信息里找改变跨面过滤的标志。固定一个靠近接缝的方向，比较两种采样结果。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L49) → [准备资源](Demo.cpp#L51-L96) → [录制命令](Demo.cpp#L98-L151)

## 实现步骤

### 1. 用六个数组层表示六个面

创建带立方体兼容位的二维图像，每面仅 4×4，使用一个 mip 和六个数组层。一个立方视图覆盖全部层，两个绑定点引用同一视图。 [Demo.cpp · L54–66](Demo.cpp#L54-L66)

### 2. 设置两种采样规则

两个采样器都选择线性过滤和边缘钳制，仅第二个加上禁止跨面过滤的创建标志。分别写入描述符，并查询两组视图与采样器组合对应的 NVX 句柄。 [Demo.cpp · L68–84](Demo.cpp#L68-L84)

### 3. 逐面填充常量色

首帧一次转换六层布局，再按层指定颜色并清除。将清除产生的传输写入同步到片元着色器采样读取，同时将整张立方贴图转成只读布局。 [Demo.cpp · L103–126](Demo.cpp#L103-L126)

### 4. 生成同一条反射方向

由平面坐标恢复球面正向的 z 分量，让固定入射方向绕法线反射。再旋转反射向量的 xz 分量，使接缝位置随时间和滑块移动。 [Cube.frag · L19–24](../assets/shaders/132_CubeSeams/Cube.frag#L19-L24)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1.) * 2.28;
float r2 = dot(p, p);
vec3 n = vec3(p, sqrt(max(0., 1. - r2)));
vec3 d = reflect(vec3(0, 0, -1), n);
float a = pc.time * .35 + pc.value * 4.;
d.xz = mat2(cos(a), -sin(a), sin(a), cos(a)) * d.xz;
```

### 5. 比较同一层级的结果

使用相同方向和显式 LOD 0 分别取样。第三档按通道取绝对差并放大 2.5 倍。球面明暗调制在差分之后执行，因此无法单独制造差异。 [Cube.frag · L25–28](../assets/shaders/132_CubeSeams/Cube.frag#L25-L28)

```glsl
vec3 aa = textureLod(smoothCube, d, 0).rgb;
vec3 bb = textureLod(sharpCube, d, 0).rgb;
vec3 c = pc.mode == 0 ? aa : pc.mode == 1 ? bb : abs(aa - bb) * 2.5;
c *= .72 + .28 * n.z;
```

## 动手验证

在左上角用 `Mode` 切换 `Seamless`、`Clamp faces`、`Difference`。

旋转反射球，比较接缝处是否出现颜色过渡。差值模式只点亮过滤结果不同的位置。

本次 Windows 验证记录为 `Two NVX handles`。

**对照实验**　暂停在球心落在纯色面内部的角度。差值档的球心应接近黑色，明亮条带集中在面相接处。拖动滑块让一条接缝越过球心，观察亮带如何跟随方向移动。

**排查方法**　若整球都亮，先核对两次取样的视图、方向和 LOD。若只想确认跨面过滤效果，使用差值图判读。句柄是否相同是驱动查询结果，无法替代实际颜色比较。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 132_CubeSeams
.\build\examples\Release\132_CubeSeams.exe
python tools/validate_examples.py --only 132 --exercise --frames 7 --capture
```

主要接口为 `EXT_non_seamless_cube_map / NVX_image_view_handle`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 丢弃矩形与反向裁剪](../131_DiscardRegions/README.md) · [下一例 · 线性颜色附件复制到深度图](../133_DepthTransfer/README.md)
