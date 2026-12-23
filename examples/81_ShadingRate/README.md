# 81 可变片元着色率

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Lens.frag](../assets/shaders/81_ShadingRate/Lens.frag)

从物理设备筛选单采样下支持的最大片元尺寸。在同一次动态渲染中改变着色率和裁剪区，两个区域使用相同像素坐标和着色器。

![81_ShadingRate · Windows · NVIDIA GeForce RTX 4080 · `1x1`](../../preview/81_ShadingRate.png)

Windows · NVIDIA GeForce RTX 4080 · `1x1`

<details>
<summary>查看 Android 真机截图</summary>

![81_ShadingRate · Android · Adreno 740 · 1x1](../../preview/81_ShadingRate_Android.png)

Android · Adreno 740 · 1x1

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 81 --exercise --frames 7 --logs build/validation/81-frame7
```

</details>

## 工作原理

粗着色让一次片元着色结果覆盖更大的像素区域。这里保持渲染目标的宽高不变，只调节管线请求的片元覆盖尺寸。用高频同心环和密集辐条作为测试图案，能直接观察采样点变稀之后的细节损失。

**设备准备**　`pipelineFragmentShadingRate` 允许在管线层面指定着色率。先枚举驱动实际提供的尺寸，再读动态命令如何选择粗、细两档。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L47) → [准备资源](Demo.cpp#L49-L83) → [录制命令](Demo.cpp#L85-L122)

## 实现步骤

### 1. 选择控制层级

启用管线级片元着色率功能。`m_Coarse` 初始为 1×1，表示还没有找到更大的覆盖区域。示例按绘制切换整块区域的着色率，不需要另外创建着色率图像。 [Demo.cpp · L20–47](Demo.cpp#L20-L47)

### 2. 查询可用尺寸

先请求数量，再枚举每个 `VkPhysicalDeviceFragmentShadingRateKHR`。只保留支持当前单采样附件的条目，用宽高乘积选面积最大的尺寸。如果只能选到 1×1，就明确报告无法做粗着色对比。 [Demo.cpp · L51–68](Demo.cpp#L51-L68)

### 3. 让着色率成为动态状态

管线提前声明 `VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR`。两个组合操作都设为 KEEP，保留本次绘制指定的管线值，避免其他来源改变比较条件。 [Demo.cpp · L70–89](Demo.cpp#L70-L89)

### 4. 在一个画面中对半比较

Compare 模式按窗口宽度分成两个裁剪矩形。左边设为 1×1，右边改用查询结果。视口与全屏三角形都保持不变，所以两边仍处于同一套连续坐标中。 [Demo.cpp · L106–119](Demo.cpp#L106-L119)

```cpp
VkExtent2D fine{1, 1};
const int parts = m_Mode == 2 ? 2 : 1;
for (int i = 0; i < parts; ++i)
{
    uint32 x = m_Extent.width * i / parts;
    VkRect2D clip = {{int(x), 0}, {m_Extent.width * (i + 1) / parts - x, m_Extent.height}};
    vkCmdSetScissor(cmd, 0, 1, &clip);
    setRate(cmd, m_Mode == 1 || i == 1 ? &m_Coarse : &fine, ops);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
    const Push params = Params();
    vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
    vkCmdDraw(cmd, 3, 1, 0, 0);
}
```

### 5. 构造可观察的高频信号

用半径生成环带，用角度形成辐条。增大 `Amount` 会提高环带的空间频率。粗着色一侧更容易丢失窄条纹，即使最终截图的像素尺寸完全相同。 [Lens.frag · L16–24](../assets/shaders/81_ShadingRate/Lens.frag#L16-L24)

## 动手验证

在左上角用 `Mode` 切换 `1x1`、`Coarse`、`Compare`。

Compare 模式下左边逐像素着色，右边共享片元结果。放大观察细环和扇叶交界处的阶梯。

本次 Windows 验证记录为 `Fine 1x1 / coarse 4x4`。

**对照实验**　暂停后选择 Compare，从低到高调整频率。观察穿过画面中线的圆环在哪一侧先出现台阶。再比较桌面和手机面板的 coarse 值，切勿把某一台显卡的最大尺寸写死到代码中。

**排查方法**　两侧效果相同时先检查查询结果、动态状态声明以及每次绘制前的 `setRate`。还要检查裁剪范围是否有重叠，防止后一次绘制覆盖前一半。截图不能用来推断性能增益。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 81_ShadingRate
.\build\examples\Release\81_ShadingRate.exe
python tools/validate_examples.py --only 81 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_fragment_shading_rate`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 片元重心坐标与解析线框](../80_Barycentrics/README.md) · [下一例 · 着色器对象与二进制重用](../82_ShaderObjects/README.md)
