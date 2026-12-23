# 143 三角形簇与分区加速结构的内存需求

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Budget.frag](../assets/shaders/143_AccelerationSizes/Budget.frag)

调用驱动的两组构建尺寸查询接口，对比三角形簇、按 64 簇成组的底层结构和按 64 个实例分区的顶层结构。只进行构建前的容量规划，未分配图中表示的整块内存。

![143_AccelerationSizes · Windows · NVIDIA GeForce RTX 4080 · `Triangle clusters`](../../preview/143_AccelerationSizes.png)

Windows · NVIDIA GeForce RTX 4080 · `Triangle clusters`

## 工作原理

给定几何或实例数量，驱动可以在创建加速结构前返回目标空间和构建暂存空间。三种请求中的 n 分别代表待生成的三角形簇数、待组织的簇数和待分区的实例数。先统一计数口径，才能理解量级和分组带来的变化。

**设备准备**　对照 `clusterAccelerationStructure` 与 `partitionedAccelerationStructure`，先确定各次查询的计数单位。这里止于空间估算，不能据此推断实际构建耗时。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L21) → [查询和启用特性](Demo.cpp#L24-L77) → [准备资源](Demo.cpp#L79-L100) → [录制命令](Demo.cpp#L149-L185)

## 实现步骤

### 1. 限制每组输入规模

取设备支持值与 64 的较小者作为每簇的三角形及顶点上限。最大实验有 4096 个实例，每 64 个一组，因此要求至少支持 64 个分区。 [Demo.cpp · L81–96](Demo.cpp#L81-L96)

### 2. 描述三角形簇

选择构建三角形簇操作，指定三分量单精度顶点，每簇最多包含一类几何。总三角形和顶点上限分别由 n 乘上各自的单簇上限得到。 [Demo.cpp · L124–134](Demo.cpp#L124-L134)

### 3. 计算底层结构数量

切到由多个簇组成的底层结构时，总簇数仍为 n，每个底层结构最多装 64 个簇，因此输出结构数为 n/64。与上一档共用簇构建尺寸查询入口。 [Demo.cpp · L138–144](Demo.cpp#L138-L144)

### 4. 切换到分区顶层结构

将 n 解释为实例数量，设每个分区容纳 64 个实例，分区数为 n/64。该分支使用另一套查询接口，返回值仍能填入通用的尺寸结构。 [Demo.cpp · L110–113](Demo.cpp#L110-L113)

```cpp
scene.instanceCount = n;
scene.maxInstancePerPartitionCount = 64;
scene.partitionCount = n / 64;
MODERN_DEVICE(vkGetPartitionedAccelerationStructuresBuildSizesNV)(m_Device, &scene, &sizes);
```

### 5. 对每个模式单独定标

由滑块产生 64 到 4096 的二次幂序列。每帧同时查询当前数量与 4096 项的需求。用最大规模的结构和暂存空间之和作分母，界面上的 KB 数值只统计当前目标结构。 [Demo.cpp · L151–164](Demo.cpp#L151-L164)

### 6. 解读三条横条

第一行绿色对应结构大小，第二行橙色对应暂存大小，第三行蓝色对应项目数占 4096 的比例。片元用横坐标与三项比例分别比较，绘出亮暗分段。 [Budget.frag · L20–23](../assets/shaders/143_AccelerationSizes/Budget.frag#L20-L23)

```glsl
int row = int(3. * p.y);
vec3 c = row == 0 ? vec3(.09, .83, .69) : row == 1 ? vec3(1., .55, .21) : vec3(.35, .57, 1.);
float mask = step(abs(fract(3. * p.y) - .5), .32) * step(.095, fract(48. * p.x));
ink += mask * c * (.16 + .84 * step(p.x, pc.data[row]));
```

## 动手验证

在左上角用 `Mode` 切换 `Triangle clusters`、`Cluster BLAS`、`Partitioned TLAS`。

拖动 Amount 在 64 至 4096 项间切换。青条为结构本体，橙条为构建临时空间，两者都以本模式 4096 项的两项之和为分母。蓝条表示数量占比。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Triangle clusters` | 1024 items / 3072 KB |
| `Cluster BLAS` | 1024 items / 184 KB |
| `Partitioned TLAS` | 1024 items / 618 KB |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　在本次 1024 项记录里，后两档都分成 16 组，蓝条应为四分之一。三档目标大小分别是 3072、184 和 618 KB。各档分母不同，跨档比较请读数字。

**排查方法**　若条长与预想不符，核对是否把暂存大小计入了显示的 KB 数值，或把每簇三角形数当成了簇数。本例只验证容量查询返回非零，未执行对应规模的构建或追踪。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 143_AccelerationSizes
.\build\examples\Release\143_AccelerationSizes.exe
python tools/validate_examples.py --only 143 --exercise --frames 7 --capture
```

主要接口为 `NV_cluster_acceleration_structure / partitioned AS`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 二态透明度微映射](../142_OpacityMap/README.md) · [下一例 · 四种视频解码会话](../144_VideoDecode/README.md)
