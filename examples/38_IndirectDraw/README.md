# 38 间接索引绘制

[全部示例](../README.md) · [上一例](../37_CascadedShadow/README.md) · [下一例](../39_OcclusionQueries/README.md)

用命令缓冲中的一组间接参数绘制地表上的成片树木。

![38 · 间接索引绘制 · Windows](../../preview/38_IndirectDraw.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![38 · 间接索引绘制 · Android](../../preview/38_IndirectDraw_Android.png)

</details>

## 工作原理

每个树木部件需要一组索引和一段实例数据。把这五项绘制参数写进 `VkDrawIndexedIndirectCommand` 数组，GPU 就能从缓冲读取绘制范围。同一批命令也供级联阴影和主场景使用，两个阶段只需切换管线与观察矩阵。

## 实现步骤

### 1. 生成变换

为 512 个实例生成位置、旋转与缩放。各个树木部件复用这组变换，树冠与树干才能出现在对应位置。把旋转和平移打包到成对的四元数中。 [IndirectDrawDemo.cpp · L305–329](IndirectDrawDemo.cpp#L305-L329)

### 2. 合并几何

连续追加每个图元的顶点和局部索引。实例记录按图元分段，每条保存旋转、对偶部、尺度和网格编号。局部索引先保持原值，顶点基址交给绘制命令。 [IndirectDrawDemo.cpp · L332–368](IndirectDrawDemo.cpp#L332-L368)

### 3. 填写间接命令

`firstIndex` 是该段的索引起点，`indexCount` 是索引项数。`vertexOffset` 单独累计前面图元的顶点数。`firstInstance` 跨过前面各段的实例，`instanceCount` 决定这一段画多少棵树。 [IndirectDrawDemo.cpp · L370–380](IndirectDrawDemo.cpp#L370-L380)

```cpp
VkDrawIndexedIndirectCommand indirectCommand = {};
indirectCommand.instanceCount = INSTANCE_COUNT;
indirectCommand.firstInstance = INSTANCE_COUNT * objCount;
// Index entries and unique vertices advance by different counts.
indirectCommand.firstIndex = demo::CheckedUint32(indices.size() - primitive->indices.size());
indirectCommand.indexCount = demo::CheckedUint32(primitive->indices.size());
indirectCommand.vertexOffset = demo::CheckedInt32(vertexBase);
m_IndirectCommands.push_back(indirectCommand);

objCount += 1;
vertexBase += primitive->vertexCount;
```

### 4. 上传命令缓冲

将结构体数组当作原始字节上传，目标用途包含间接缓冲与传输目的。顶点、索引、实例和间接参数分别装入对应的设备缓冲。 [IndirectDrawDemo.cpp · L410–463](IndirectDrawDemo.cpp#L410-L463)

### 5. 按设备能力提交

支持 `multiDrawIndirect` 时一次给出整组命令数和单条结构大小。否则循环提交单条，用序号乘结构大小作为字节偏移。两条路径读同一份数据。 [IndirectDrawDemo.cpp · L632–649](IndirectDrawDemo.cpp#L632-L649)

## 动手验证

核对面板上的 Supported，打开 Debug，调节阴影分区。观察树木分布与右上角的深度图集。

**对照实验**　设第一部分是由 4 个顶点组成、使用 6 个索引的四边形。第二部分的 `firstIndex` 应为 6，`vertexOffset` 应为 4，`firstInstance` 应为 512。把前两者混用会读到错误的顶点。

**排查方法**　树冠与树干错位时先查实例段起点和变换复用。只有第二组以后的网格破碎时，分别核对索引项数、顶点数与字节偏移，三者的单位不同。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 38_IndirectDraw
.\build\examples\Release\38_IndirectDraw.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 38 --frames 12
```

## 关联文件

- [主程序](IndirectDrawDemo.cpp)
- [着色器 38_IndirectDraw](../assets/shaders/38_IndirectDraw/)
- [级联与视锥计算](../common/ShadowCascades.h)

## 单例验证

```powershell
python tools/validate_examples.py --only 38 --frames 12 --capture
```

检查 `build/validation/38_IndirectDraw.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 38 --exercise --frames 36 --logs build/validation/options
```
