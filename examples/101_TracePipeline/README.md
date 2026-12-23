# 101 光追管线、着色器绑定表与位置获取

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Camera.rgen](../assets/shaders/101_TracePipeline/Camera.rgen) · [Sky.rmiss](../assets/shaders/101_TracePipeline/Sky.rmiss) · [Crystal.rchit](../assets/shaders/101_TracePipeline/Crystal.rchit)

使用射线生成、未命中、最近命中三组着色器，按设备对齐要求构造着色器绑定表。最近命中阶段直接向加速结构获取顶点，计算世界空间法线。

![101_TracePipeline · Windows · NVIDIA GeForce RTX 4080 · `Direct`](../../preview/101_TracePipeline.png)

Windows · NVIDIA GeForce RTX 4080 · `Direct`

## 工作原理

光追管线把一次像素求色拆到射线生成、未命中和最近命中三个阶段。着色器绑定表（SBT）保存各组的驱动句柄，追踪命令指定从表中哪些位置读取记录。两种调度方式共享场景和着色器，区别在于表地址与启动尺寸由命令直接提供，还是从设备内存取出。

**设备准备**　从 [100 号](../100_RayQueries/README.md)的加速结构继续。`rayTracingPipeline` 引入独立的光追阶段，`rayTracingPositionFetch` 让命中阶段取得顶点。间接发射另查 `rayTracingPipelineTraceRaysIndirect2`。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L22) → [查询和启用特性](Demo.cpp#L25-L84) → [准备资源](Demo.cpp#L86-L104) → [录制命令](Demo.cpp#L167-L184)

## 实现步骤

### 1. 申请光追管线与位置获取

复用 100 号的场景构建逻辑，另启用光追管线及命中三角形位置获取。[创建场景](Demo.cpp#L106-L110) 时还要给底层结构传入允许数据访问的标志，使最近命中阶段能取回顶点。 [Demo.cpp · L25–84](Demo.cpp#L25-L84)

### 2. 让阶段与组对应

读取三个着色器模块。射线生成与未命中各占一个通用组，第三个为三角形命中组，只填最近命中着色器索引。其余未用入口明确标成未使用。 [Demo.cpp · L106–140](Demo.cpp#L106-L140)

### 3. 构造对齐后的绑定表

查询组句柄大小与基地址对齐，将每条记录步幅向上取整。驱动返回的句柄紧密排列，拷入目标缓冲时要分别按目标步幅写入，起始设备地址也要对齐。最后得到三个独立的地址区域。 [Demo.cpp · L142–165](Demo.cpp#L142-L165)

### 4. 填写间接参数

射线生成记录写入地址与长度，未命中和命中表再各写步幅。调度宽高取自画布，深度为 1。将完整结构放进可间接读取且可取设备地址的缓冲。 [Demo.cpp · L91–103](Demo.cpp#L91-L103)

```cpp
command.raygenShaderRecordAddress = m_RayGen.deviceAddress;
command.raygenShaderRecordSize = m_RayGen.size;
command.missShaderBindingTableAddress = m_Miss.deviceAddress;
command.missShaderBindingTableSize = m_Miss.size;
command.missShaderBindingTableStride = m_Miss.stride;
command.hitShaderBindingTableAddress = m_Hit.deviceAddress;
command.hitShaderBindingTableSize = m_Hit.size;
command.hitShaderBindingTableStride = m_Hit.stride;
command.width = m_Extent.width;
command.height = m_Extent.height;
command.depth = 1;
m_Address = Address(NewBuffer(sizeof(command),
    VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, &command));
```

### 5. 选择直接或间接发射

Direct 在 `Record` 中用 `vkCmdTraceRaysKHR` 直接传入各区。其余模式先绑定相同管线、描述符和常量，再让 `vkCmdTraceRaysIndirect2KHR` 从地址读取整套参数。这里的间接数据由 CPU 在初始化时准备。 [Demo.cpp · L167–184](Demo.cpp#L167-L184)

### 6. 传递射线载荷

以启动编号定位像素，在相机空间构造射线并发起追踪。射线没有命中时，`Sky.rmiss` 根据方向计算天空和地面网格。返回后统一把载荷的 RGB 写入画布。 [Camera.rgen · L18–27](../assets/shaders/101_TracePipeline/Camera.rgen#L18-L27)

### 7. 从顶点还原法线

在物体空间用三角形两条边叉乘，乘以世界到物体矩阵线性部分的转置，将法线变换到世界空间。最后按入射方向调整朝向。第三档把法线编码成颜色并叠加边线。 [Crystal.rchit · L18–23](../assets/shaders/101_TracePipeline/Crystal.rchit#L18-L23)

```glsl
vec3 a = gl_HitTriangleVertexPositionsEXT[0];
vec3 b = gl_HitTriangleVertexPositionsEXT[1];
vec3 c = gl_HitTriangleVertexPositionsEXT[2];
vec3 n = normalize(transpose(mat3(gl_WorldToObjectEXT)) * cross(c - a, b - a));
vec3 v = -gl_WorldRayDirectionEXT;
n = faceforward(n, -v, n);
```

## 动手验证

在左上角用 `Mode` 切换 `Direct`、`Indirect 2`、`Triangle normals`。

Direct 使用直接调用，Indirect 2 把绑定表地址和调度尺寸放在缓冲区。最后一档显示逐三角形法线和边线。

本次 Windows 验证记录为 `Three SBT regions / stride 64`。

**对照实验**　暂停后在 Direct 与 Indirect 2 间切换，同一像素应命中相同晶面。再选 Triangle normals，根据不同面的颜色检查法线方向与三角形边界。与 100 号比较时只对比几何布局，两例地面着色不同。

**排查方法**　直接路径正常、间接路径异常时，逐项比对三个区域的地址、步幅和大小，尤其是字节数和记录数的单位。两条路径都错时先检查 SBT 起点、组索引与着色器载荷位置。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 101_TracePipeline
.\build\examples\Release\101_TracePipeline.exe
python tools/validate_examples.py --only 101 --exercise --frames 7 --capture
```

主要接口为 `Ray tracing pipeline / position fetch / maintenance1`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 光线查询与实例级阴影](../100_RayQueries/README.md) · [下一例 · 光追命中对象与调用重排](../102_InvocationReorder/README.md)
