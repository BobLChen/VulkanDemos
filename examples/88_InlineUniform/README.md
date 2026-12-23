# 88 内联常量块与模板更新

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Cloud.frag](../assets/shaders/88_InlineUniform/Cloud.frag)

把两组 vec4 的原始 32 字节直接保存在描述符集中。这里描述符数量按字节计算，用更新模板填充整块数据。

![88_InlineUniform · Windows · NVIDIA GeForce RTX 4080 · `Dawn`](../../preview/88_InlineUniform.png)

Windows · NVIDIA GeForce RTX 4080 · `Dawn`

<details>
<summary>查看 Android 真机截图</summary>

![88_InlineUniform · Android · Adreno 740 · Dawn](../../preview/88_InlineUniform_Android.png)

Android · Adreno 740 · Dawn

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 88 --exercise --frames 7 --logs build/validation/88-frame7
```

</details>

## 工作原理

常见的常量缓冲描述符保存资源引用。内联常量块直接把少量字节存在描述符集中，着色器仍按常量块读取。本例只传一个暗色和一个亮色，两组四分量浮点数一共 32 字节，正好适合用更新模板一次覆盖。

## 实现步骤

### 1. 同时预算字节与绑定数

布局里的 32 表示字节数。池里的 32 也是字节容量，另一个结构中的 `maxInlineUniformBlockBindings` 才表示允许多少个内联块绑定。这里的预算为一套集合、一个绑定、32 字节。 [Demo.cpp · L23–31](Demo.cpp#L23-L31)

```cpp
auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 32, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
VkDescriptorPoolInlineUniformBlockCreateInfo blocks{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_INLINE_UNIFORM_BLOCK_CREATE_INFO};
blocks.maxInlineUniformBlockBindings = 1;
VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 32};
VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, &blocks};
poolInfo.maxSets = poolInfo.poolSizeCount = 1;
poolInfo.pPoolSizes = &size;
VkDescriptorPool pool;
MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool));
```

### 2. 分配集合

从刚才创建的池中按相同布局分配 `table`。此时已经有保存内联数据的地方，无需另建常量缓冲或映射相应内存。 [Demo.cpp · L33–37](Demo.cpp#L33-L37)

### 3. 固定更新规则

模板条目选中绑定 0、目标起点 0、长度 32，输入数据从偏移 0 开始。把模板与目标布局关联起来。后续切换主题就只需要提供新的数据地址。 [Demo.cpp · L38–43](Demo.cpp#L38-L43)

```cpp
VkDescriptorUpdateTemplateEntry entry{0, 0, 32, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 0, 1};
VkDescriptorUpdateTemplateCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_UPDATE_TEMPLATE_CREATE_INFO};
info.descriptorUpdateEntryCount = 1;
info.pDescriptorUpdateEntries = &entry;
info.descriptorSetLayout = set;
MODERN_CHECK(MODERN_DEVICE(vkCreateDescriptorUpdateTemplate)(m_Device, &info, nullptr, &update));
```

### 4. 选择一行颜色

每行 8 个浮点数，前四个是暗色，后四个是亮色。`vkUpdateDescriptorSetWithTemplate` 在绘制前将整行写入集合。绘制时仍通过普通集合绑定接口让片元阶段访问它。 [Demo.cpp · L51–59](Demo.cpp#L51-L59)

### 5. 解释画面上的颜色变化

五轮正弦扰动改变渐变坐标，着色器再用这个坐标插值两端颜色。日轮和地面遮挡在插值后计算，因而切换色表时山脊形状可以保持不变。 [Cloud.frag · L11–22](../assets/shaders/88_InlineUniform/Cloud.frag#L11-L22)

## 动手验证

在左上角用 `Mode` 切换 `Dawn`、`Dusk`、`Infrared`。

切换清晨、黄昏和红外调色。所有渐变参数来自内联块。

本次 Windows 验证记录为 `32 inline bytes / 0 uniform buffers`。

**对照实验**　关闭动画，在 Dawn、Dusk 与 Infrared 之间切换。先盯住同一处山脊比较轮廓，再看上下端色彩。保持模式不变拖动 `Amount`，这次主要改变山脊而非色表。

**排查方法**　若只有第二种颜色错误，检查 CPU 数组的后 16 字节和着色器第二个 `vec4` 的偏移。若集合分配失败，把内联块绑定数和池的字节预算分开核对，不要把两个颜色误填成两个字节。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 88_InlineUniform
.\build\examples\Release\88_InlineUniform.exe
python tools/validate_examples.py --only 88 --exercise --frames 7 --capture
```

主要接口为 `inlineUniformBlock / descriptor update template`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 推送描述符和维护扩展 6](../87_PushDescriptors/README.md) · [下一例 · 子组循环移位与簇内交换](../89_SubgroupRotate/README.md)
