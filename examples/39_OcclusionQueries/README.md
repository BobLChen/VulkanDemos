# 39 遮挡查询

[全部示例](../README.md) · [上一例](../38_IndirectDraw/README.md) · [下一例](../40_QueryStatistics/README.md)

让深度测试结果参与球体的可见性判断。

![39 · 遮挡查询 · Windows](../../preview/39_OcclusionQueries.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![39 · 遮挡查询 · Android](../../preview/39_OcclusionQueries_Android.png)

</details>

## 工作原理

遮挡查询统计一段绘制中通过测试的样本数。这里为 1024 个球分别保留计数，用主视角测可见性，再从上方观察哪些球被保留。CPU 在提交完成后才读到本帧结果，因此绘制决策使用已有的上一轮统计。

## 实现步骤

### 1. 分配查询槽

查询类型为遮挡查询，每个球一个槽位。球编号同时对应变换、查询槽和结果数组下标，移动相机时仍保持同样的对应关系。 [OcclusionQueryDemo.cpp · L136–140](OcclusionQueryDemo.cpp#L136-L140)

### 2. 准备测量区域

在通道外重置查询池。先在主相机的区域绘制测量用几何，再清除用于测试的颜色与深度，为正式着色准备干净的附件。重置槽位与清除附件是两项操作。 [OcclusionQueryDemo.cpp · L356–387](OcclusionQueryDemo.cpp#L356-L387)

### 3. 包住单个球的绘制

每个球的矩阵写好后，以相同的下标开始和结束查询。精确标志要求统计通过测试的样本数量，因此可以设定大于零的可见阈值。 [OcclusionQueryDemo.cpp · L238–254](OcclusionQueryDemo.cpp#L238-L254)

```cpp
for (int32 i = 0; i < OBJECT_COUNT; ++i)
{
    m_MVPParam.model = m_ObjModels[i];
    m_MVPParam.view  = camera.GetView();
    m_MVPParam.proj  = camera.GetProjection();

    m_SimpleMaterial->BeginObject();
    m_SimpleMaterial->SetLocalUniform("uboMVP",      &m_MVPParam,         sizeof(ModelViewProjectionBlock));
    m_SimpleMaterial->EndObject();

    vkCmdBeginQuery(commandBuffer, m_QueryPool, i, VK_QUERY_CONTROL_PRECISE_BIT);

    m_SimpleMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, i);
    m_ModelSphere->meshes[0]->DrawOnly(commandBuffer);

    vkCmdEndQuery(commandBuffer, m_QueryPool, i);
}
```

### 4. 取回计数

提交并呈现后，用 64 位格式读取全部槽位，步幅为一个 64 位计数。等待标志保证结果就绪，也意味着它可能成为 CPU 等待 GPU 的位置。 [OcclusionQueryDemo.cpp · L94–107](OcclusionQueryDemo.cpp#L94-L107)

### 5. 按样本数筛选

正式绘制把不超过 50 个样本的球标记为可跳过。启用 EnableQuery 才执行跳过逻辑。因此非常小但确实可见的球也可能被省掉。 [OcclusionQueryDemo.cpp · L286–300](OcclusionQueryDemo.cpp#L286-L300)

## 动手验证

移动相机并切换 EnableQuery。上半屏是主相机，下半屏从另一方向看同一批通过筛选的球。被其他球遮住的对象，在俯视图里更容易辨认。

**对照实验**　假设计数依次为 0、50、51。开启筛选时只有第三个球保留。关闭后再看俯视图，三者都应提交。移动后等一帧再比较，排除结果回读延迟。

**排查方法**　保留集合抖动时，先检查计数是否在 50 附近反复跨过阈值。全部为零时，再查查询重置、深度测试与结果数组步幅。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 39_OcclusionQueries
.\build\examples\Release\39_OcclusionQueries.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 39 --frames 12
```

## 关联文件

- [主程序](OcclusionQueryDemo.cpp)
- [早期版本的操作动画](../../preview/39_GpuQuery.gif)
- [着色器 39_OcclusionQueries](../assets/shaders/39_OcclusionQueries/)
- [Line.vert](../assets/shaders/39_OcclusionQueries/Line.vert)、[Simple.vert](../assets/shaders/39_OcclusionQueries/Simple.vert)、[Solid.vert](../assets/shaders/39_OcclusionQueries/Solid.vert)、[Line.frag](../assets/shaders/39_OcclusionQueries/Line.frag)、[Simple.frag](../assets/shaders/39_OcclusionQueries/Simple.frag)、[Solid.frag](../assets/shaders/39_OcclusionQueries/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 39 --frames 12 --capture
```

检查 `build/validation/39_OcclusionQueries.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `EnableQuery`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 39 --exercise --frames 36 --logs build/validation/options
```
