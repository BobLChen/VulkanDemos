# 87 推送描述符和维护扩展 6

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Portal.comp](../assets/shaders/87_PushDescriptors/Portal.comp)

命令缓冲直接推送输出图像和颜色参数。Windows 的 Vulkan 1.4 路径使用 maintenance6 结构化命令，Android 使用 KHR 扩展命令。

![87_PushDescriptors · Windows · NVIDIA GeForce RTX 4080 · `Cyan`](../../preview/87_PushDescriptors.png)

Windows · NVIDIA GeForce RTX 4080 · `Cyan`

<details>
<summary>查看 Android 真机截图</summary>

![87_PushDescriptors · Android · Adreno 740 · Cyan](../../preview/87_PushDescriptors_Android.png)

Android · Adreno 740 · Cyan

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 87 --exercise --frames 7 --logs build/validation/87-frame7
```

</details>

## 工作原理

将资源绑定信息写进命令缓冲，适合每次调度只换少量资源的场合。本例同时使用两种推送方式。推送描述符指定输出图和参数缓冲的位置，推送常量则直接提供时间、宽高比与滑块值。前者引用的资源必须在命令执行期间保持有效。

**设备准备**　Windows 走 Vulkan 1.4 的 `pushDescriptor` 和 `maintenance6` 路径。Android 在 1.3 上登记 `VK_KHR_push_descriptor`，读代码时要把构造函数和录制处的两个平台分支配对。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L20) → [查询和启用特性](Demo.cpp#L23-L49) → [准备资源](Demo.cpp#L51-L83) → [录制命令](Demo.cpp#L85-L120)

## 实现步骤

### 1. 确认平台路径

Windows 使用 Vulkan 1.4 的推送描述符与 maintenance6 功能，Android 检查 KHR 扩展。两端共用相同的着色器和绑定号，只有发出命令的接口不同。 [Demo.cpp · L9–20](Demo.cpp#L9-L20)

### 2. 定义推送布局

建立带推送标志的集合布局。绑定 0 是存储图像，绑定 1 是常量缓冲。三种主题各自占 16 字节，前三个浮点数控制颜色，最后一个控制环绕方向的分段数。这里无需从池中分配集合。 [Demo.cpp · L51–82](Demo.cpp#L51-L82)

### 3. 准备两项写入

先将画布转换到 GENERAL 布局。图像描述信息引用该视图，缓冲描述信息引用当前模式对应的 `m_Themes[m_Mode]`。两条写入各有一个描述符，第二条明确选择绑定 1。 [Demo.cpp · L87–98](Demo.cpp#L87-L98)

### 4. 推送到计算阶段

桌面端把管线布局、阶段掩码和两条写入装入 `VkPushDescriptorSetInfo`。零初始化使集合号为 0。接着用另一份结构提交推送常量。移动端用 `vkCmdPushDescriptorSetKHR` 和 `vkCmdPushConstants` 完成同样的工作。 [Demo.cpp · L105–116](Demo.cpp#L105-L116)

```cpp
VkPushDescriptorSetInfo set{VK_STRUCTURE_TYPE_PUSH_DESCRIPTOR_SET_INFO};
set.layout = m_Layout;
set.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
set.descriptorWriteCount = 2;
set.pDescriptorWrites = writes;
MODERN_DEVICE(vkCmdPushDescriptorSet2)(cmd, &set);
VkPushConstantsInfo constants{VK_STRUCTURE_TYPE_PUSH_CONSTANTS_INFO};
constants.layout = m_Layout;
constants.stageFlags = VK_SHADER_STAGE_ALL;
constants.size = sizeof(p);
constants.pValues = &p;
MODERN_DEVICE(vkCmdPushConstants2)(cmd, &constants);
```

### 5. 让数据参与着色

调度按 8×8 分组。着色器以极角乘主题第四分量划分圆周，以半径的对数划分环带。最后将主题颜色与亮度相乘，写入推送描述符指定的目标。 [Portal.comp · L24–33](../assets/shaders/87_PushDescriptors/Portal.comp#L24-L33)

## 动手验证

在左上角用 `Mode` 切换 `Cyan`、`Vermilion`、`Lime`。

三种主题各指向一个不同的常量缓冲区，隧道颜色和径向分段同步改变。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Cyan` | Push via core 1.4 / no pool | Push via KHR / no pool |
| `Vermilion` | Push via core 1.4 / no pool | Push via KHR / no pool |
| `Lime` | Push via core 1.4 / no pool | Push via KHR / no pool |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停动画后切换三档，检查圆周分段是否依次为 4、7、11。再单独拖动 `Amount`，亮度随半径的变化频率会改变。比较手机和桌面截图，确认相同视觉参数来自两种不同的调用方式。

**排查方法**　画面能更新但主题不换时，检查 `writes[1]` 指向的缓冲、范围和绑定号。一次调度开始前必须有与当前布局匹配的推送状态，不能依赖上一个命令缓冲中的记录。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 87_PushDescriptors
.\build\examples\Release\87_PushDescriptors.exe
python tools/validate_examples.py --only 87 --exercise --frames 7 --capture
```

主要接口为 `Push descriptors / maintenance6`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 主机与最优平铺图像直接拷贝](../86_HostImageCopy/README.md) · [下一例 · 内联常量块与模板更新](../88_InlineUniform/README.md)
