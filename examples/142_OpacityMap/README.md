# 142 二态透明度微映射

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Facet.rchit](../assets/shaders/142_OpacityMap/Facet.rchit)

按第三级细分把每个三角形划分为 64 个微三角形。用 1 位表示每个区域的不透明度，把掩码构建为独立的微映射加速结构，并在构建底层三角形结构时引用它。

![142_OpacityMap · Windows · NVIDIA GeForce RTX 4080 · `Cutout`](../../preview/142_OpacityMap.png)

Windows · NVIDIA GeForce RTX 4080 · `Cutout`

<details>
<summary>查看 --predecessor 运行截图</summary>

![142_OpacityMap · 早期接口 · Cutout](../../preview/142_OpacityMap_Predecessor.png)

早期接口 · Cutout

构建本例后，在仓库根目录执行下列命令。单独指定输出目录，保留用于对照的默认路径截图。

```powershell
python tools/validate_examples.py --only 142 --predecessor --exercise --frames 7 --capture --logs build/validation/142-early
```

</details>

## 工作原理

一块三角形表面可以预先记录哪些微小区域允许射线穿过。每细分一级，微三角形数量乘四。第三级得到 64 个区域，两态格式每区只需要一个比特。把它挂到几何上后，遍历阶段即可处理空洞，最近命中着色器只负责给实际命中点着色。

**设备准备**　用 `--predecessor` 对照 EXT 与 KHR 两条路径。两边都检查 `micromap`，KHR 路径还会启用 `deviceAddressCommands`。然后追踪微映射怎样挂到三角形数据上。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L37) → [查询和启用特性](Demo.cpp#L40-L158) → [准备资源](Demo.cpp#L290-L295) → [录制命令](Demo.cpp#L358-L367)

## 实现步骤

### 1. 选择构建接口

默认路径开启 KHR 设备地址命令和不透明度微映射。传入 `--predecessor` 时改用 EXT 的独立微映射对象。两条路径复用同一组掩码和场景，适合在同一设备上比较。 [Demo.cpp · L11–37](Demo.cpp#L11-L37)

### 2. 打包二十四个面的数据

每个面的记录包含字节偏移、细分等级和两态格式。一个面使用两个 32 位字，第二个字为第一个字逐位取反。奇偶面使用不同花纹，但每个面都恰好有 32 位为 1。 [Demo.cpp · L221–230](Demo.cpp#L221-L230)

```cpp
constexpr uint32 count = 24;
VkMicromapTriangleKHR triangles[count]{};
uint32 bits[count * 2]{};
for (uint32 i = 0; i < count; ++i)
{
    // Level 3 gives 64 one-bit microtriangles, or 8 bytes per face.
    triangles[i] = {8 * i, 3, VK_OPACITY_MICROMAP_FORMAT_2_STATE_KHR};
    bits[2 * i] = i % 2 ? 0x3c3cc3c3u : 0xf0f00f0fu;
    bits[2 * i + 1] = ~bits[2 * i];
}
```

### 3. 上传并对齐

多留 127 字节，将设备地址向上对齐到 128 字节边界。把相同的位移加到映射指针再复制。掩码与三角形记录分别上传，各自满足起点对齐要求。 [Demo.cpp · L160–169](Demo.cpp#L160-L169)

### 4. 建立微映射结构

将使用计数、掩码地址、记录地址与记录步幅写入几何数据。指定微映射加速结构类型，查询大小后按 256 字节对齐选择存储地址，再由地址范围创建对象。 [Demo.cpp · L236–262](Demo.cpp#L236-L262)

### 5. 提交构建并建立读取依赖

按设备属性对齐暂存地址，发出构建命令。用屏障将本次结构写入同步到下一次结构构建读取。随后把微映射引用接到原始三角形的扩展链上。 [Demo.cpp · L268–287](Demo.cpp#L268-L287)

### 6. 对照早期接口

EXT 分支使用单独的大小查询、对象创建和构建命令，并把微映射写入同步到加速结构构建读取。两条路径都选择无额外索引缓冲的顺序关联方式。 [Demo.cpp · L172–216](Demo.cpp#L172-L216)

### 7. 在底层构建前插入数据

公共场景先调用可重写的 `Triangles`，然后才创建包含 24 个三角形的底层加速结构。这里决定了上一步附加的数据能否参与底层构建。 [Rays.h · L102–103](../common/modern/Rays.h#L102-L103)

```cpp
Triangles(g);
const auto bottom = BuildTree(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, g, 24, flags);
```

### 8. 观察保留下来的表面

通过实例号、原始图元号和重心坐标绘制三种外观。线框档描绘的是原始三角形边界，微小空洞仍由微映射决定，二者分属不同粒度。 [Facet.rchit · L25–37](../assets/shaders/142_OpacityMap/Facet.rchit#L25-L37)

## 动手验证

在左上角用 `Mode` 切换 `Cutout`、`Surface ID`、`Wireframe`。

追加 `--predecessor` 选择旧版 `VK_EXT_opacity_micromap` 接口。

观察晶体的镂空。切换表面编号和线框模式确认能透过正面看到背面或背景。默认使用 KHR 构建接口。

| 模式 | Windows 首轮记录 | 早期接口首轮记录 |
| --- | --- | --- |
| `Cutout` | KHR / 1,536 opacity bits | EXT / 1,536 opacity bits |
| `Surface ID` | KHR / 1,536 opacity bits | EXT / 1,536 opacity bits |
| `Wireframe` | KHR / 1,536 opacity bits | EXT / 1,536 opacity bits |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　手算掩码净大小为 24×64 = 1536 位，即 192 字节。最后一面的起点是 23×8 = 184 字节。保持相同视角比较两条路径的截图，应优先对照孔洞分布，再看表面颜色。

**排查方法**　如果所有孔洞消失，检查偏移单位、每面使用计数、底层构建前的几何扩展链以及管线的微映射标志。192 字节只包含原始比特，不包含记录、驱动结构和暂存空间。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 142_OpacityMap
.\build\examples\Release\142_OpacityMap.exe
python tools/validate_examples.py --only 142 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_opacity_micromap`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 光追库的稳定着色器组句柄](../141_RayLibrary/README.md) · [下一例 · 三角形簇与分区加速结构的内存需求](../143_AccelerationSizes/README.md)
