# 120 描述符堆与按索引推送数据

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Heap.comp](../assets/shaders/120_DescriptorHeap/Heap.comp)

按驱动的对齐、描述符大小和保留区要求分配资源堆。直接写入一条存储图像和三条缓冲区描述符，使用无管线布局的堆管线及 vkCmdPushDataEXT 选择参数。

![120_DescriptorHeap · Windows · NVIDIA GeForce RTX 4080 · `Mint`](../../preview/120_DescriptorHeap.png)

Windows · NVIDIA GeForce RTX 4080 · `Mint`

## 工作原理

图像和缓冲区的描述符可以编码在同一段资源堆中。着色器按描述符类型和数组下标解释地址，因此必须把图像占用的字节数换算成缓冲描述符的槽数。只要事先写好三种样式，切换颜色与花瓣数时就只需传递一个索引。

**设备准备**　对照 [83 号](../83_DescriptorBuffer/README.md)按偏移选择记录的做法。这里启用 `descriptorHeap` 和 `shaderUntypedPointers`，沿着堆基址、记录步幅和着色器收到的索引计算目标位置。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L19) → [查询和启用特性](Demo.cpp#L22-L66) → [准备资源](Demo.cpp#L68-L123) → [录制命令](Demo.cpp#L125-L137)

## 实现步骤

### 1. 申请堆访问能力

本例使用核心 1.4、无类型指针、维护特性、缓冲区设备地址和描述符堆。创建管线和分配内存时都要用到这套能力，不能只改着色器声明。 [Demo.cpp · L22–66](Demo.cpp#L22-L66)

### 2. 计算有效区长度

令缓冲描述符大小为步幅。图像占用槽数向上取整得到 `first`，再为三种样式保留三槽。将有效区末尾对齐后，额外留出设备要求的保留区。 [Demo.cpp · L72–76](Demo.cpp#L72-L76)

```cpp
const auto align = limits.resourceHeapAlignment;
const auto stride = limits.bufferDescriptorSize;
const auto first = (limits.imageDescriptorSize + stride - 1) / stride;
const auto used = ((first + 3) * stride + align - 1) & ~(align - 1);
const auto length = used + limits.minResourceHeapReservedRange;
```

### 3. 对齐两种地址

多分配最多一个对齐单位减一的空间，向上对齐 GPU 起始地址。把相同的位移加到 CPU 映射指针上，保证主机写的位置与 GPU 绑定的位置一致。 [Demo.cpp · L77–83](Demo.cpp#L77-L83)

### 4. 编码四条资源记录

在堆首写入画布的二维存储图像描述符。另建三块 16 字节参数缓冲，前三个浮点数是颜色，第四个控制角向频率。调用 `vkWriteResourceDescriptorsEXT` 将各自的地址范围编码到目标槽。 [Demo.cpp · L85–108](Demo.cpp#L85-L108)

### 5. 绑定并选择样式

用堆管线标志和空管线布局创建计算管线。绑定资源堆后，先把所选槽号作为浮点数存入 `data[0]`，再用 `vkCmdPushDataEXT` 推送整份参数。 [Demo.cpp · L112–135](Demo.cpp#L112-L135)

### 6. 按类型解释下标

从 `styles` 取样式，把极角乘上第四个分量，再用径向扰动生成花形。输出始终写入 `outputs[0]`，所以切换模式只影响输入的缓冲描述符。 [Heap.comp · L29–34](../assets/shaders/120_DescriptorHeap/Heap.comp#L29-L34)

```glsl
vec4 style = styles[int(pc.data.x)].palette;
float w = atan(p.y, p.x), r = length(p);
float bands = cos(w * style.w + pc.time * 1.4 + sin(22. * r) * pc.value * 3.);
float d = abs(r - .28 - bands * .095);
vec3 rgb = vec3(.01, .025, .071) + style.rgb * (.055 / (.04 + d) + .24 * exp(-2. * r) * cos(d * 148.));
imageStore(outputs[0], xy, vec4(rgb, 1));
```

## 动手验证

在左上角用 `Mode` 切换 `Mint`、`Ultraviolet`、`Amber`。

切换调色方案，观察同一个堆中被选中的缓冲区索引。与83号对比两套描述符接口的资源定位方式。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Mint` | Raw descriptors / buffer index 2 |
| `Ultraviolet` | Raw descriptors / buffer index 3 |
| `Amber` | Raw descriptors / buffer index 4 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　假设图像描述符占 64 字节，缓冲描述符占 32 字节，则三个样式位于字节 64、96、128，对应索引 2、3、4。把它们和日志比较，再数三种模式的 3、7、13 个角向周期。具体大小以设备查询为准。

**排查方法**　首档正常而其余档异常时，检查步幅是否误用了 16 字节的参数长度。所有档都异常时，检查 CPU 指针补偿、保留区起点和画布布局。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 120_DescriptorHeap
.\build\examples\Release\120_DescriptorHeap.exe
python tools/validate_examples.py --only 120 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_descriptor_heap`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 长向量、复制构造和融合乘加](../119_LongVectors/README.md) · [下一例 · FP8 与 BF16 精度和量化误差](../121_Precision/README.md)
