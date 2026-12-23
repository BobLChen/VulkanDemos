# 96 空描述符与逐管线鲁棒性

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/96_RobustDescriptors/Main.comp)

显式写入 VK_NULL_HANDLE 并开启 nullDescriptor，用管线鲁棒性结构分别指定图像和缓冲区行为。可选光照来自空资源时贡献为零。

![96_RobustDescriptors · Windows · NVIDIA GeForce RTX 4080 · `Bound`](../../preview/96_RobustDescriptors.png)

Windows · NVIDIA GeForce RTX 4080 · `Bound`

## 工作原理

一个可选的光源参数缺席时，仍希望沿用同一套绑定布局。启用空描述符能力后，可以向指定槽位显式写一个空缓冲描述符。本例从该槽位读取的颜色分量为零，底色和基础光束仍然保留。资源缺失由有效的描述符状态表达，不能用忘记更新集合来替代。

**设备准备**　`pipelineRobustness` 让本例能按管线选择访问策略。对比 `robustBufferAccess2`、`robustImageAccess2` 和 `nullDescriptor` 的检查，区分缓冲越界、图像越界和空描述符。

按执行顺序阅读　[版本与扩展](Demo.cpp#L9-L17) → [查询和启用特性](Demo.cpp#L20-L70) → [准备资源](Demo.cpp#L72-L103) → [录制命令](Demo.cpp#L105-L116)

## 实现步骤

### 1. 选择鲁棒访问能力

Vulkan 1.4 提供逐管线的鲁棒性策略，本例还请求 robustness2 的缓冲、图像及空描述符功能。先确认功能位，再决定管线可选择的访问行为。 [Demo.cpp · L20–70](Demo.cpp#L20-L70)

### 2. 建立正常资源

绑定 0 对应写入的画布，绑定 1 对应含四个浮点数的常驻颜色，绑定 2 留给可选光源。两个输入均声明为存储缓冲，后续可以用同一套着色器比较。 [Demo.cpp · L74–80](Demo.cpp#L74-L80)

### 3. 写入显式空描述符

构造缓冲信息时将句柄设为 `VK_NULL_HANDLE`，偏移为 0，范围为 `VK_WHOLE_SIZE`。随后以正常的描述符更新调用把这条记录写到绑定 2。该槽位已经有定义明确的内容。 [Demo.cpp · L81–88](Demo.cpp#L81-L88)

```cpp
VkDescriptorBufferInfo absent{VK_NULL_HANDLE, 0, VK_WHOLE_SIZE};
VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
write.dstSet = m_Table;
write.dstBinding = 2;
write.descriptorCount = 1;
write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
write.pBufferInfo = &absent;
vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
```

### 4. 设置本条管线的访问策略

将缓冲和图像的鲁棒性行为分别设为第二版规则，再把策略结构交给计算管线创建函数。该配置与允许写入空描述符的功能位各有作用。 [Demo.cpp · L89–101](Demo.cpp#L89-L101)

### 5. 分离基础光与可选光

Bound 取常驻颜色，Null 取空缓冲，Split 则以画面中线为界左右选择。两条路径共享波形、光束衰减和环境底色，唯一变化是叠加的光色。 [Main.comp · L28–35](../assets/shaders/96_RobustDescriptors/Main.comp#L28-L35)

```glsl
bool present = pc.mode == 0 || (pc.mode == 2 && uv.x < .5);
vec4 light = present ? resident : optional;
float beam = exp(-abs(p.y - .16 * sin(p.x * 7. + pc.time)) * (6. + pc.value * 17.));
vec3 rgb = vec3(.03, .09, .21) * (.5 + .44 * cos(p.y * 22.)) + (vec3(.11, .24, .48) + light.rgb) * beam;
if (all(lessThan(xy, dims)))
{
    imageStore(result, xy, vec4(rgb, 1));
}
```

## 动手验证

在左上角用 `Mode` 切换 `Bound`、`Null`、`Split`。

对比有效光照和空光照，Split 左半使用真实缓冲区，右半读取空描述符。

本次 Windows 验证记录为 `Explicit null buffer / zero contribution`。

**对照实验**　暂停后选择 Split，看同一条波形经过中线时是否仅颜色发生变化。再切到 Null，整条光束仍应可辨。如果整幅图消失，需要排查公共的输出路径。

**排查方法**　遇到描述符无效的错误时，先核对逻辑设备的 `nullDescriptor` 是否已启用，再检查绑定 2 的更新是否执行。本例没有通过故意越界来验证所有鲁棒性规则。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 96_RobustDescriptors
.\build\examples\Release\96_RobustDescriptors.exe
python tools/validate_examples.py --only 96 --exercise --frames 7 --capture
```

主要接口为 `pipelineRobustness / VK_KHR_robustness2`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 捕获、导出和重建管线二进制](../95_PipelineBinary/README.md) · [下一例 · 低位宽纹理与 HDR 块压缩](../97_TextureFormats/README.md)
