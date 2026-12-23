# 149 窗口与无窗口呈现能力

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Bars.frag](../assets/shaders/149_SurfaceQuery/Bars.frag)

使用 EXT 呈现维护接口读取 FIFO 对应的最小图像数和兼容模式数，并在每帧呈现之后等待围栏。Android 还通过 GOOGLE_surfaceless_query 对比空表面与真实窗口，Windows 在图像数量满足条件时直接以 FIFO Latest Ready 创建交换链，面板标出是否实际选中。

![149_SurfaceQuery · Windows · NVIDIA GeForce RTX 4080 · `Formats`](../../preview/149_SurfaceQuery.png)

Windows · NVIDIA GeForce RTX 4080 · `Formats`

<details>
<summary>查看 Android 真机截图</summary>

![149_SurfaceQuery · Android · Adreno 740 · Formats](../../preview/149_SurfaceQuery_Android.png)

Android · Adreno 740 · Formats

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 149 --exercise --frames 7 --logs build/validation/149-frame7
```

</details>

## 工作原理

表面查询有三个不同问题。真实窗口列出了什么，空表面能提前查到什么，用某一呈现模式创建交换链又有哪些约束。本例按平台分别验证后两项。与 126 号逐帧切换的方式相比，这里允许桌面在创建时直接选定 Latest Ready，因此两个实验的结果可能不同。

**设备准备**　两个平台都请求 `swapchainMaintenance1`。Windows 还检查 `presentModeFifoLatestReady`，Android 通过实例扩展 `VK_GOOGLE_surfaceless_query` 探索无表面查询。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L62) → [查询和启用特性](Demo.cpp#L65-L108) → [准备资源](Demo.cpp#L110-L154) → [录制命令](Demo.cpp#L156-L192)

## 实现步骤

### 1. 接入表面维护功能

启用第二版表面能力查询和 EXT 的表面、交换链维护扩展。通过创建回调保存框架实际使用的窗口表面，后续所有带窗口的查询都复用该对象。 [Demo.cpp · L16–21](Demo.cpp#L16-L21)

### 2. 在桌面选择创建模式

先枚举真实窗口的全部模式。遇到 Latest Ready 时专门按它重新查询能力，检查申请图像数满足上下限。通过后才更改创建参数并记录 `m_SelectedLatest`。 [Demo.cpp · L22–52](Demo.cpp#L22-L52)

### 3. 区分平台扩展

Android 请求空表面查询，桌面请求最新就绪的 FIFO 模式特性。桌面不会调用这里的空表面分支，状态中的 `n/a` 表示该路径没有提供对照数值。 [Demo.cpp · L55–61](Demo.cpp#L55-L61)

### 4. 收集两份数量

先查询窗口格式和模式数量。手机再用空表面句柄查询相同两项。桌面则检查完整模式列表，分别保留是否列出和创建时是否选中两个布尔值。 [Demo.cpp · L112–126](Demo.cpp#L112-L126)

### 5. 查询基准模式的限制

明确指定 FIFO，再读取其最小图像数和兼容模式数量。这里仍查询基准模式，即使交换链实际使用 Latest Ready，第三档读数的含义也不变。 [Demo.cpp · L128–135](Demo.cpp#L128-L135)

### 6. 为三档选择数据

对前两档，a 表示窗口读数，b 表示空表面读数。第三档改为最小图像数与兼容模式数。桌面的模式档额外标记实际启用、仅列出或未列出。 [Demo.cpp · L158–167](Demo.cpp#L158-L167)

```cpp
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Present);
        const uint32 a = m_Mode == 0 ? m_Formats : m_Mode == 1 ? m_Modes : m_Minimum;
        const uint32 b = m_Mode == 0 ? m_AnyFormats : m_Mode == 1 ? m_AnyModes : m_Compatible;
        m_Stats = m_Mode == 2 ? "FIFO min / compatible " : "Window / surfaceless ";
        m_Stats += std::to_string(a) + " / " + (b ? std::to_string(b) : "n/a");
#if !PLATFORM_ANDROID
        if (m_Mode == 1)
        {
            m_Stats += m_SelectedLatest ? " / latest active" : m_HasLatest ? " / latest listed" : " / no latest";
        }
```

### 7. 把数量映射成双环

每个环以极角乘以对应数量，取小数部分产生分段。外环显示第一个值，内环显示第二个值。数量为零时关掉高亮分段，仅保留很暗的底色。 [Bars.frag · L20–28](../assets/shaders/149_SurfaceQuery/Bars.frag#L20-L28)

### 8. 呈现结束后复用围栏

呈现前将围栏结构交给当前交换链。之后等待围栏，再重置供下一帧使用。最后的结果检查要求窗口格式、模式、FIFO 最小图像数和兼容数量均非零。 [Demo.cpp · L194–198](Demo.cpp#L194-L198)

```cpp
virtual void AfterPresent() override
{
    MODERN_CHECK(vkWaitForFences(m_Device, 1, &m_Fence, VK_TRUE, 2000000000ull));
    MODERN_CHECK(vkResetFences(m_Device, 1, &m_Fence));
}
```

## 动手验证

在左上角用 `Mode` 切换 `Formats`、`Modes`、`Queue depth`。

前两种模式外环为窗口格式数或模式数，内环为无表面查询结果。第三种显示 FIFO 最小图像数和兼容模式数。没有对应接口的路径标为 n/a。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Formats` | Window / surfaceless 7 / n/a | Window / surfaceless 5 / 5 |
| `Modes` | Window / surfaceless 5 / n/a / latest active | Window / surfaceless 4 / 3 |
| `Queue depth` | FIFO min / compatible 2 / 3 | FIFO min / compatible 5 / 1 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　手机实测窗口与空表面都返回 5 个格式，但模式数分别为 4 和 3，说明数量也应以真实窗口复查。桌面模式档为 `latest active`，再对照 126 号的兼容模式回退记录。

**排查方法**　若误以为第三档尾数是当前交换链图像数，回到 `allowed.presentModeCount` 查看来源。如果模式已列出却没有选中，检查创建回调中该模式特有的图像数限制。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 149_SurfaceQuery
.\build\examples\Release\149_SurfaceQuery.exe
python tools/validate_examples.py --only 149 --exercise --frames 7 --capture
```

主要接口为 `EXT_surface_maintenance1 / present fence`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · GPU 解压与间接命令](../148_GDeflate/README.md) · [下一例 · 移动片段密度图的高精度区域](../150_DensityOffset/README.md)
