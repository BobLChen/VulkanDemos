# 124 三维图像切片视图与通用布局

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Volume.comp](../assets/shaders/124_VolumeViews/Volume.comp)

用扩展的64位图像标志创建三维图像。第六层作为二维视图，第四至第十一层作为三维存储视图。上传和读取都保持通用布局，额外查询当前队列的最优传输粒度。

![124_VolumeViews · Windows · NVIDIA GeForce RTX 4080 · `Plane 6`](../../preview/124_VolumeViews.png)

Windows · NVIDIA GeForce RTX 4080 · `Plane 6`

## 工作原理

同一份三维纹理可以经不同视图读取。二维视图固定深度索引，三维切片视图把原体积内的一段深度重新编号为从零开始的窗口。两个视图重叠时可以用相同纹素做自检。统一布局减少了布局转换，复制写入到着色器读取之间仍需要内存依赖。

**设备准备**　对照 `image2DViewOf3D`、`sampler2DViewOf3D` 和 `imageSlicedViewOf3D`，把能否创建二维视图、能否采样、能否限定切片范围分开检查。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L22) → [查询和启用特性](Demo.cpp#L25-L85) → [准备资源](Demo.cpp#L89-L156) → [录制命令](Demo.cpp#L158-L177)

## 实现步骤

### 1. 查询实际队列族

先枚举队列族，再把最优图像传输粒度查询结构接到当前图形队列族。界面展示的是该队列的报告值，后面复制的范围仍是完整体积。 [Demo.cpp · L91–101](Demo.cpp#L91-L101)

### 2. 创建可切片的体积

使用扩展标志链写入二维视图兼容位和三种图像用途。创建 128×128×16 的三维 RGBA8 图像，只有一个数组层。16 属于深度维度。 [Demo.cpp · L103–114](Demo.cpp#L103-L114)

### 3. 生成可辨别深度的数据

将 z、y、x 依次展开成线性地址。绿色只跟 x 有关，红色和蓝色随深度变化。这样即使两次取样落在不同切片，也能用绿通道检查横坐标。 [Demo.cpp · L115–130](Demo.cpp#L115-L130)

### 4. 建立两个重叠视图

二维视图指向从零计数的 z = 6。三维窗口从 z = 4 开始，共 8 层，局部编号 0 到 7 对应原图的 4 到 11。 [Demo.cpp · L131–135](Demo.cpp#L131-L135)

```cpp
auto planeView = View(m_Image, info.format, VK_IMAGE_VIEW_TYPE_2D, nullptr, 1, 1, 6);
VkImageViewSlicedCreateInfoEXT section{VK_STRUCTURE_TYPE_IMAGE_VIEW_SLICED_CREATE_INFO_EXT};
section.sliceOffset = 4;
section.sliceCount = 8;
auto window = View(m_Image, info.format, VK_IMAGE_VIEW_TYPE_3D, &section);
```

### 5. 上传并同步

将固定切面作为组合图像采样器，窗口作为存储图像绑定。首帧把图像切换到通用布局，复制整个体积，再通过屏障让后续两种读取都能看见新数据。 [Demo.cpp · L138–173](Demo.cpp#L138-L173)

### 6. 比较采样与整数读取

用归一化坐标和最近点采样器读取固定切面。再将坐标转换到整数纹素，随横坐标和时间选择窗口内部的 z。最后选一路或按 Amount 混合。 [Volume.comp · L22–27](../assets/shaders/124_VolumeViews/Volume.comp#L22-L27)

```glsl
vec2 q = uv * .995;
ivec2 at = ivec2(q * 128.);
vec3 a = textureLod(plane, q, 0.).rgb;
int z = clamp(int((q.x + .1 * sin(pc.time)) * 8.), 0, 7);
vec3 b = imageLoad(window, ivec3(at, z)).rgb;
vec3 rgb = pc.mode == 0 ? a : pc.mode == 1 ? b : mix(a, b, pc.value);
```

## 动手验证

在左上角用 `Mode` 切换 `Plane 6`、`Volume window`、`Combine`。

对比固定切片、横向分带采样八层以及混合结果。Amount 调整混合比例。

本次 Windows 验证记录为 `Optimal transfer 1 x 1 x 1`。

**对照实验**　暂停后寻找局部 z = 2 的分带。它对应原图 z = 6，按相同纹素读取时，两路颜色应一致。切到混合档来回拖动滑块，这条带应保持稳定。

**排查方法**　若重合区落在错误位置，检查是否把原图深度又加进了 `imageLoad` 的局部下标。若三维窗口越界，核对深度、窗口长度与数组层数三个独立字段。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 124_VolumeViews
.\build\examples\Release\124_VolumeViews.exe
python tools/validate_examples.py --only 124 --exercise --frames 7 --capture
```

主要接口为 `3D sliced views / unified layouts / extended flags`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 设备分配清零与显存驻留优先级](../123_PageableMemory/README.md) · [下一例 · 呈现编号、等待和逐帧围栏](../125_PresentWait/README.md)
