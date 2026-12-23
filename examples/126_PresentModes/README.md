# 126 动态呈现模式与刷新间隔查询

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Frames.frag](../assets/shaders/126_PresentModes/Frames.frag)

按指定表面和 FIFO 模式查询兼容列表，筛除当前图像数量不满足的模式，再在每次呈现时选择。支持呈现时间扩展的表面额外查询刷新耗时。

![126_PresentModes · Windows · NVIDIA GeForce RTX 4080 · `FIFO`](../../preview/126_PresentModes.png)

Windows · NVIDIA GeForce RTX 4080 · `FIFO`

## 工作原理

同一条交换链能否逐帧切换呈现方式，取决于当前表面的兼容模式集合和交换链创建参数。先求出真正可用的模式列表，再把界面选择转换为列表中的具体值。这样即使设备枚举出了某种模式，也可以解释它为何没有在当前窗口生效。

## 实现步骤

### 1. 以基准模式查询兼容项

指定表面和 FIFO，先查询数量再分配数组取回列表。同步检查计时和第二版呈现编号是否都受支持，满足条件才设置相应交换链标志。 [Demo.cpp · L48–66](Demo.cpp#L48-L66)

### 2. 逐项核对图像数量

只保留示例关心的四种模式。把候选模式重新放入查询输入，取得它自己的图像数上下限。请求数低于下限或大于非零上限时跳过该候选。 [Demo.cpp · L69–78](Demo.cpp#L69-L78)

### 3. 在创建时声明可切换范围

确认集合中仍有 FIFO，再将它作为初始模式。把允许列表插到原有的创建链前面，并保留原链。后续逐帧选择从这份列表取值。 [Demo.cpp · L79–84](Demo.cpp#L79-L84)

```cpp
if (!Supports(VK_PRESENT_MODE_FIFO_KHR)) return;
info.presentMode=VK_PRESENT_MODE_FIFO_KHR;
enabled.presentModeCount=uint32(allowed.size());
enabled.pPresentModes=allowed.data();
enabled.pNext=info.pNext;
info.pNext=&enabled;
```

### 4. 读取表面刷新周期

当设备和表面支持计时时，查询交换链的 `refreshDuration`。保存原始数值用于换算微秒。另让逐帧呈现信息指向成员变量 `active`，以便在下一步更新。 [Demo.cpp · L92–104](Demo.cpp#L92-L104)

### 5. 执行选择策略

每帧先预设 FIFO。第二档仅在列表中找到 Latest Ready 才切换。第三档优先选 Mailbox，其次尝试 Immediate，两者均不可用时保留基准值。 [Demo.cpp · L109–122](Demo.cpp#L109-L122)

### 6. 显示实际路径

请求其他模式却仍使用 FIFO 时明确写入回退提示。将当前允许项数与刷新时长附在标签后，再把选择结构交给呈现操作。图案颜色由菜单档位控制。 [Demo.cpp · L123–126](Demo.cpp#L123-L126)

```cpp
if (mode!=0 && active==VK_PRESENT_MODE_FIFO_KHR) label="FIFO fallback";
stats=label+" / "+std::to_string(allowed.size())+" modes";
stats+=interval?" / "+std::to_string(interval/1000)+" us":" / no duration";
GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&selection);
```

## 动手验证

在左上角用 `Mode` 切换 `FIFO`、`Latest ready`、`Low queueing`。

观察实际呈现模式。第二档尝试最新就绪帧，第三档优先邮箱模式。表面不支持时明确显示 FIFO fallback。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `FIFO` | FIFO / 3 modes / 16666 us |
| `Latest ready` | FIFO fallback / 3 modes / 16666 us |
| `Low queueing` | Mailbox / 3 modes / 16666 us |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　用本次报告的 16666 微秒换算，刷新频率约为 60 Hz。对照三行记录，第二档回退，第三档选中 Mailbox。这里的刷新周期并不等于本程序渲染一帧用掉的时间。

**排查方法**　如果列表中能枚举到某模式却无法切换，按兼容列表、图像数约束、创建时启用列表的顺序检查。`no duration` 只说明未得到周期数值，仍可检查模式切换。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 126_PresentModes
.\build\examples\Release\126_PresentModes.exe
python tools/validate_examples.py --only 126 --exercise --frames 7 --capture
```

主要接口为 `Swapchain maintenance / FIFO latest ready / timing`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 呈现编号、等待和逐帧围栏](../125_PresentWait/README.md) · [下一例 · 低延迟标记与呈现节奏](../127_LatencyMarkers/README.md)
