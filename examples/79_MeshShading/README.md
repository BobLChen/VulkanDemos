# 79 任务着色器与网格簇剔除

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Sea.task](../assets/shaders/79_MeshShading/Sea.task) · [Sea.mesh](../assets/shaders/79_MeshShading/Sea.mesh) · [Sea.frag](../assets/shaders/79_MeshShading/Sea.frag)

任务着色器决定每个网格簇是否生成。每个网格工作组用 32 个线程写入 25 个顶点和 32 个三角形，在 GPU 上实时生成波面。

![79_MeshShading · Windows · NVIDIA GeForce RTX 4080 · `Ocean`](../../preview/79_MeshShading.png)

Windows · NVIDIA GeForce RTX 4080 · `Ocean`

## 工作原理

将海面划分成 24×16 个网格簇。每个簇覆盖 4×4 个小格，生成 5×5 个顶点和 32 个三角形。任务阶段只负责判断簇是否需要生成，网格阶段负责给出完整的顶点与三角形索引。先决定整块是否可见，就能在计算波高前跳过被剔除的区域。

**设备准备**　登记 `VK_EXT_mesh_shader` 后，分别检查 `taskShader` 和 `meshShader`。本例把剔除和几何生成分到两个阶段，只启用其中一个无法运行整条管线。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L52) → [准备资源](Demo.cpp#L54-L81) → [录制命令](Demo.cpp#L83-L108)

## 实现步骤

### 1. 连接三个着色阶段

检查 `taskShader` 和 `meshShader` 两个功能位。按任务、网格、片元的顺序设置三个阶段。把 `pVertexInputState` 和 `pInputAssemblyState` 设为空，几何体直接由 `Sea.mesh` 生成。该路径无需上传海面的顶点和索引。 [Demo.cpp · L54–81](Demo.cpp#L54-L81)

### 2. 发起任务网格

发送时间、模式和幅度参数后调用 `vkCmdDrawMeshTasksEXT`。三个维度是工作组数量，乘积 384 对应候选簇数。任务阶段每组只有一个调用。 [Demo.cpp · L101–106](Demo.cpp#L101-L106)

### 3. 筛选网格簇

将工作组坐标写入共享载荷 `tile`。用簇中心计算离原点的距离，第三档再与随时间变化的边界比较。通过时发射一个网格工作组，未通过时发射零个。 [Sea.task · L17–20](../assets/shaders/79_MeshShading/Sea.task#L17-L20)

```glsl
tile = gl_WorkGroupID.xy;
vec2 p = (tile + .5) / vec2(12, 8) - 1.;
bool keep = pc.mode != 2 || length(p) < .42 + pc.value * .65 + .13 * sin(p.x * 7. + pc.time);
EmitMeshTasksEXT(keep ? 1u : 0u, 1, 1);
```

### 4. 设置输出规模

32 个调用共同执行 `SetMeshOutputsEXT(25,32)`。只有编号 0 到 24 的调用写顶点。局部坐标用除五取商与余数得到，簇起点却要乘四，这样相邻两块会计算相同的边界位置。 [Sea.mesh · L12–23](../assets/shaders/79_MeshShading/Sea.mesh#L12-L23)

### 5. 计算连续的波面

将全局网格坐标除以 96 和 64，叠加正弦与余弦得到波高。Ocean 用波高和明暗渐变着色，Meshlets 以簇编号生成颜色，方便定位簇边界。 [Sea.mesh · L23–32](../assets/shaders/79_MeshShading/Sea.mesh#L23-L32)

### 6. 把每格拆成两个三角形

调用 `i` 负责一个三角形，`i/2` 选小格。每行有 4 个小格但有 5 个顶点，故行首索引要多跳过一个顶点。奇偶调用使用两套局部偏移，共享对角线。 [Sea.mesh · L34–35](../assets/shaders/79_MeshShading/Sea.mesh#L34-L35)

```glsl
uint f = i / 2, j = f + f / 4;
gl_PrimitiveTriangleIndicesEXT[i] = j + ((i & 1u) == 0u ? uvec3(0, 1, 5) : uvec3(5, 1, 6));
```

## 动手验证

在左上角用 `Mode` 切换 `Ocean`、`Meshlets`、`Island mask`。

用 Meshlets 检查分块边界，用 Island mask 在任务阶段逐簇裁掉海面边缘。

本次 Windows 验证记录为 `384 tasks / 32 triangles per meshlet`。

**对照实验**　暂停后先用 Meshlets 数横纵分块，再切换到 Island mask 调小 `Amount`。边缘应整块消失。全保留时最多输出 384 × 32 = 12288 个三角形，面板上的 384 是候选任务数。

**排查方法**　接缝开裂时先看相邻簇末列与首列算出的 UV 是否相同。若缺失每簇末尾几个三角形，检查写三角形索引的语句是否误放进 `i < 25` 的顶点分支。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 79_MeshShading
.\build\examples\Release\79_MeshShading.exe
python tools/validate_examples.py --only 79 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_mesh_shader`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 动态顶点输入与光栅状态](../78_DynamicVertex/README.md) · [下一例 · 片元重心坐标与解析线框](../80_Barycentrics/README.md)
