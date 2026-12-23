# 40 图形管线统计

[全部示例](../README.md) · [上一例](../39_OcclusionQueries/README.md) · [下一例](../41_ComputeShader/README.md)

在绘制时统计输入图元和不同着色阶段的工作量。

![40 · 图形管线统计 · Windows](../../preview/40_QueryStatistics.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![40 · 图形管线统计 · Android](../../preview/40_QueryStatistics_Android.png)

</details>

## 工作原理

管线统计查询一次可以返回多个计数器。它们分别描述输入装配、顶点着色、裁剪和片元着色等阶段处理了多少工作。即使几何完全不变，相机改变屏幕覆盖面积后，片元阶段的工作量也可能变化。

## 实现步骤

### 1. 指定统计项目

创建管线统计查询池，把需要的计数器标志按位或起来。这里启用了八项，包括两个细分阶段。没有启用细分的绘制得到零值是正常现象。 [QueryStatisticsDemo.cpp · L136–149](QueryStatisticsDemo.cpp#L136-L149)

### 2. 划定测量起点

重置查询槽，开始渲染并绘制背景。背景完成后才在槽 0 开启查询，保证装饰画面不会被误算成模型工作量。 [QueryStatisticsDemo.cpp · L219–245](QueryStatisticsDemo.cpp#L219-L245)

### 3. 确定测量终点

遍历模型网格、设置变换并逐个绘制。材质提交结束后立即关闭查询，随后才绘制面板。改变面板大小不会直接增加查询中的图元数量。 [QueryStatisticsDemo.cpp · L248–265](QueryStatisticsDemo.cpp#L248-L265)

### 4. 解读返回数组

从槽 0 读取一条结果。这个槽包含多个统计量，每个按 64 位解释，返回顺序由统计标志位顺序决定。不要把一条中的八项误解为八次独立查询。 [QueryStatisticsDemo.cpp · L96–105](QueryStatisticsDemo.cpp#L96-L105)

```cpp
vkGetQueryPoolResults(
    m_Device,
    m_QueryPool,
    0,
    1,
    sizeof(uint64) * QUERY_STATS_COUNT,
    m_QueryStats,
    sizeof(uint64),
    VK_QUERY_RESULT_64_BIT
);
```

### 5. 对照面板标签

将每个计数与对应名称一同显示。输入顶点数、顶点着色器调用数和裁剪后图元数有不同含义，索引复用和裁剪都会让数值出现差异。 [QueryStatisticsDemo.cpp · L108–122](QueryStatisticsDemo.cpp#L108-L122)

## 动手验证

移动观察视角，比较输入装配统计与片元着色统计，留意两者随屏幕覆盖范围变化的差别。

**对照实验**　保持同一份模型，先让它填满画面，再远离它。输入装配收到的索引和三角形数量应基本不变，片元调用通常明显减少。计数器只表示工作量，不能换算成毫秒。

**排查方法**　如果切换视角后面板数字总是对不上，先核对查询起止点，再按标志位顺序核对名称与结果槽。片元调用包含实际硬件执行的额外工作，未必等于最终可见像素数。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 40_QueryStatistics
.\build\examples\Release\40_QueryStatistics.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 40 --frames 12
```

## 关联文件

- [主程序](QueryStatisticsDemo.cpp)
- [着色器 40_QueryStatistics](../assets/shaders/40_QueryStatistics/)
- [Solid.vert](../assets/shaders/40_QueryStatistics/Solid.vert)、[Solid.frag](../assets/shaders/40_QueryStatistics/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 40 --frames 12 --capture
```

检查 `build/validation/40_QueryStatistics.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
