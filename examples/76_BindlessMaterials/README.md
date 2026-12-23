# 76 可变长度描述符数组与非一致索引

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Swatches.frag](../assets/shaders/76_BindlessMaterials/Swatches.frag)

一次绘制使用一组运行期长度的采样器。布局声明 32 项，实际分配 12 项，只写入前 8 项。片元经 nonuniformEXT 选择不同纹理，录制后且提交前更新槽位 0。

![76_BindlessMaterials · Windows · NVIDIA GeForce RTX 4080 · `Studio`](../../preview/76_BindlessMaterials.png)

Windows · NVIDIA GeForce RTX 4080 · `Studio`

<details>
<summary>查看 Android 真机截图</summary>

![76_BindlessMaterials · Android · Adreno 740 · Studio](../../preview/76_BindlessMaterials_Android.png)

Android · Adreno 740 · Studio

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 76 --exercise --frames 7 --logs build/validation/76-frame7
```

</details>

## 工作原理

同一枚全屏三角形覆盖许多球体，邻近片元可能选择不同纹理。要支持这一点，布局上限、实际分配的数组长度、已写入槽位数必须分别管理。着色器还要将索引标成非一致，让实现知道同一组调用不一定访问相同资源。

**设备准备**　沿着 `runtimeDescriptorArray`、`descriptorBindingVariableDescriptorCount` 和 `descriptorBindingPartiallyBound`，分别对照着色器声明、集合分配和纹理写入。最后再查非一致索引和绑定后更新需要的功能位。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L69) → [准备资源](Demo.cpp#L158-L169) → [录制命令](Demo.cpp#L171-L209)

## 实现步骤

### 1. 明确所需能力

运行期数组允许在着色器声明中省略长度。可变描述符数量决定分配时的长度，部分绑定允许未使用的位置留空，非一致索引支持不同片元选不同图，绑定后更新则允许在本例的录制时序中改写槽位。 [Demo.cpp · L20–69](Demo.cpp#L20-L69)

### 2. 定义数组绑定

只有一个绑定，类型为组合图像采样器，上限 32。可变数量、部分绑定和绑定后更新三个标志都作用在该绑定上，布局也要声明配合绑定后更新的描述符池。 [Demo.cpp · L73–88](Demo.cpp#L73-L88)

```cpp
VkDescriptorBindingFlags flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
                                 VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT |
                                 VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;
VkDescriptorSetLayoutBindingFlagsCreateInfo info{
    VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
info.bindingCount = 1;
info.pBindingFlags = &flags;
const VkDescriptorSetLayoutBinding descriptorBindings[] = {
    {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 32, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}};
VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
layoutInfo.pNext = &info;
layoutInfo.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
layoutInfo.bindingCount = 1;
layoutInfo.pBindings = descriptorBindings;
VkDescriptorSetLayout array = VK_NULL_HANDLE;
MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &layoutInfo, nullptr, &array));
```

### 3. 分配实际容量

用 `VkDescriptorSetVariableDescriptorCountAllocateInfo` 把本集合的容量设成 12。池按上限 32 预留以兼容部分驱动。分配 12 项不代表可以直接读取全部 12 项。 [Demo.cpp · L95–122](Demo.cpp#L95-L122)

### 4. 上传条纹纹理

生成 8 张 64×64 的 RGBA8 小图，用编号改变条纹斜率和颜色。把图像及采样器依次写到数组的 0 到 7 号槽。余下四个已分配位置保持未写入。 [Demo.cpp · L125–156](Demo.cpp#L125-L156)

### 5. 让片元选择材质

先从单元格算出编号，编织模式额外叠加细网格坐标。取模把编号限制在已写入区域，再用 `nonuniformEXT(id)` 选择图像。`textureLod` 显式采样第 0 级。 [Swatches.frag · L24–41](../assets/shaders/76_BindlessMaterials/Swatches.frag#L24-L41)

```glsl
int id = (cell.x + cell.y * 5 + 384) % 8;
if (pc.mode == 2)
{
    id = (id + int(uv.x * 128.) + int(uv.y * 128.)) % 8;
}
if (radius < .76)
{
    vec3 n = normalize(vec3(p, sqrt(.76 - radius)));
    vec2 tc = asin(clamp(n.xy, -1., 1.)) / 3.14159 + .5 + vec2(.1 * pc.time, 0.);
    vec3 base = textureLod(maps[nonuniformEXT(id)], tc, 0.).rgb;
    float d = max(dot(n, normalize(vec3(-.35, -.53, .8))), 0.);
    float fresnel = pow(1. - n.z, 2.);
    rgb = base * (.26 + .76 * d) + vec3(.3, .56, .88) * fresnel;
    if (pc.mode != 0)
    {
        rgb += .64 * pow(d, 22.);
    }
}
```

### 6. 在录制后换一张图

绘制已记录但还没有提交。将 `m_Tiles[slot]` 重新写入数组第 0 项，其他槽位保持不变。这一时机不能直接推广为任意修改正在被 GPU 读取的描述符。 [Demo.cpp · L189–208](Demo.cpp#L189-L208)

## 动手验证

在左上角用 `Mode` 切换 `Studio`、`Glazed ceramic`、`Weave`。

将 Amount 从左拖至右，观察使用第 0 个槽位的球如何更换条纹。Weave 模式把不同纹理的选择细化到同一个球的局部。

本次 Windows 验证记录为 `32 declared / 12 allocated / 8 used`。

**对照实验**　暂停后用 Studio 模式把 `Amount` 从最左拖到最右。观察哪些球体跟着第 0 项换色，再切到 Weave 看选择频率如何从按球体变化变为按细网格变化。三种模式的分配量都应保持 32、12、8。

**排查方法**　如果只有若干球变黑，先打印最终索引，确认小于 8。若更新时验证层报警，同时检查绑定标志、布局和池的更新标志。仅仅声明可变长度并不能授权录制后的改写。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 76_BindlessMaterials
.\build\examples\Release\76_BindlessMaterials.exe
python tools/validate_examples.py --only 76 --exercise --frames 7 --capture
```

主要接口为 `descriptorIndexing / nonuniformEXT`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 按设备地址遍历 GPU 粒子链](../75_BufferDeviceAddress/README.md) · [下一例 · GPU 剔除与间接绘制计数](../77_IndirectCount/README.md)
