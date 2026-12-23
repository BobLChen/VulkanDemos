# 112 次级命令嵌套和混合渲染

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Paint.frag](../assets/shaders/112_NestedCommands/Paint.frag)

允许在一次动态渲染中混用主命令缓冲内的绘制和次级执行。第二个次级命令缓冲由第一个次级执行。最后通过 maintenance10 结构化结束命令提交。

![112_NestedCommands · Windows · NVIDIA GeForce RTX 4080 · `Inline`](../../preview/112_NestedCommands.png)

Windows · NVIDIA GeForce RTX 4080 · `Inline`

## 工作原理

命令可以在不同层次分别录制，执行时仍落在同一次动态渲染内。这里把窗口分成三栏。主命令缓冲负责左栏，第一个次级负责中栏，嵌套的次级负责右栏。结果图像既显示绘制内容，也显示实际走到了哪一层。

**设备准备**　`nestedCommandBuffer` 允许命令缓冲嵌套，`nestedCommandBufferRendering` 进一步覆盖渲染区间。沿执行命令逐层确认渲染状态从哪里继承。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L19) → [查询和启用特性](Demo.cpp#L22-L72) → [准备资源](Demo.cpp#L74-L95) → [录制命令](Demo.cpp#L108-L154)

## 实现步骤

### 1. 准备两个次级缓冲

它们来自与主命令兼容的命令池，级别明确设置为 SECONDARY。创建一条共用的图形管线。示例还要求设备支持渲染区间中的次级嵌套、混合执行和结构化结束命令。 [Demo.cpp · L74–93](Demo.cpp#L74-L93)

### 2. 将一栏绘制封装成独立操作

`Fill` 按编号设置视口和裁剪范围，第三栏吸收宽度整数除法的余数。每个缓冲都绑定所需管线并推送自己的栏号，不能依赖之前另一个缓冲恰好留下的绘制状态。 [Demo.cpp · L97–105](Demo.cpp#L97-L105)

### 3. 声明允许混合执行

主渲染信息同时允许内联命令和次级命令。为次级准备动态渲染继承信息，指定一个 RGBA8 颜色附件和单采样，再用继续渲染标志开始次级录制。 [Demo.cpp · L118–133](Demo.cpp#L118-L133)

### 4. 从最深层向外录制

当模式为 2 时，先录好 `m_Layers[1]` 的右栏，再录制 `m_Layers[0]` 的中栏和执行右栏的命令。只有子缓冲结束录制之后，父缓冲才能引用已完成的命令序列。 [Demo.cpp · L135–144](Demo.cpp#L135-L144)

```cpp
for (int i = m_Mode - 1; i >= 0; --i)
{
    MODERN_CHECK(vkBeginCommandBuffer(m_Layers[i], &start));
    Fill(m_Layers[i], i + 1);
    if (i == 0 && m_Mode == 2)
    {
        vkCmdExecuteCommands(m_Layers[0], 1, &m_Layers[1]);
    }
    MODERN_CHECK(vkEndCommandBuffer(m_Layers[i]));
}
```

### 5. 回到主命令缓冲

开始动态渲染，直接画左栏。模式大于零才执行第一个次级。嵌套模式由该次级继续执行更深一层。最后用 `vkCmdEndRendering2KHR` 结束渲染区间。 [Demo.cpp · L145–152](Demo.cpp#L145-L152)

### 6. 用花瓣数识别来源

栏号乘三再加五得到角向频率，三栏分别画出 5、8、11 瓣的图案。色相也跟随栏号改变，便于发现某层遗漏了推送常量。 [Paint.frag · L16–22](../assets/shaders/112_NestedCommands/Paint.frag#L16-L22)

## 动手验证

在左上角用 `Mode` 切换 `Inline`、`Secondary`、`Nested`。

由左至右依次出现主命令、一级次级、嵌套次级产生的花纹。第三档应同时显示三组图形。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Inline` | 1 command buffers |
| `Secondary` | 2 command buffers |
| `Nested` | 3 command buffers |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　依次切换 Inline、Secondary、Nested，画面应从左到右逐栏填满。最后一档在主命令中只直接执行一次次级命令，试着沿 `m_Layers[0]` 找到第三栏的真正入口。

**排查方法**　中栏存在但右栏缺失时先检查倒序录制和次级内的执行命令。若开始执行就报警，核对继承的附件格式、样本数、渲染内容标志和设备支持的嵌套能力。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 112_NestedCommands
.\build\examples\Release\112_NestedCommands.exe
python tools/validate_examples.py --only 112 --exercise --frames 7 --capture
```

主要接口为 `Nested command buffers / maintenance7 + 10`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 深度钳制区间、偏移单位与可见性](../111_DepthRange/README.md) · [下一例 · 设备生成的计算命令序列](../113_GeneratedCommands/README.md)
