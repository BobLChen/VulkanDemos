# 154 片段测试、浮点极值与帧边界

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Bounds.frag](../assets/shaders/154_FragmentBounds/Bounds.frag)

使用 AMD 早晚片段测试执行模式，丢弃轮廓外的片段，在片段着色器内用浮点原子最小值和最大值记录水平覆盖范围。把帧编号附加到呈现信息，并读取 GPA 可用性能块数量。

![154_FragmentBounds · Windows · AMD Radeon(TM) Graphics · `Disc`](../../preview/154_FragmentBounds.png)

Windows · AMD Radeon(TM) Graphics · `Disc`

## 工作原理

将所有通过形状判断的片元横坐标看成一个集合，集合的最大值减最小值就是水平覆盖跨度。每个片元只需对两个浮点数做原子更新。CPU 用形状的解析宽度独立复算，就能验证坐标变换与剔除条件，无需读回整张图再寻找轮廓。

**设备准备**　从基础功能 `fragmentStoresAndAtomics` 追到 `shaderBufferFloat32AtomicMinMax`，确认片元能够更新浮点边界。再单独检查 `shaderEarlyAndLateFragmentTests` 对应的测试阶段。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L23) → [查询和启用特性](Demo.cpp#L26-L81) → [准备资源](Demo.cpp#L83-L110) → [录制命令](Demo.cpp#L112-L151)

## 实现步骤

### 1. 启用片元写入和测试能力

请求片元阶段存储与原子操作、缓冲浮点极值以及 AMD 早晚片元测试。帧边界扩展为呈现附加帧号，GPA 接口只用于查询可用性能块数量。 [Demo.cpp · L26–81](Demo.cpp#L26-L81)

### 2. 准备极值缓冲与深度附件

以 8 字节存储两个单精度数，绑定到片元阶段。创建匹配画布尺寸的 D32 深度附件，并开启管线的深度状态。帧结束标签关联本帧的画布图像。 [Demo.cpp · L85–106](Demo.cpp#L85-L106)

### 3. 设置每帧的初值

在呈现链上写入从 1 开始的帧编号。将最小值初始设为 1，最大值初始设为 0，使任何合法横坐标都能更新范围。按帧清理颜色和深度，深度清除值为 0.65。 [Demo.cpp · L114–133](Demo.cpp#L114-L133)

### 4. 先裁出形状再更新极值

按宽高比修正横轴，椭圆再把 x 除以 1.62。圆与椭圆使用欧氏距离，菱形用两个分量绝对值之和。轮廓外直接丢弃，留下的片元才对原始归一化横坐标做原子操作。 [Bounds.frag · L25–36](../assets/shaders/154_FragmentBounds/Bounds.frag#L25-L36)

```glsl
vec2 p = (uv - .5) * vec2(pc.aspect, 1.);
if (pc.mode == 1)
{
    p.x /= 1.62;
}
float d = pc.mode == 2 ? dot(abs(p), vec2(1.)) : length(p);
if (d > .34)
{
    discard;
}
atomicMin(lowest, uv.x);
atomicMax(highest, uv.x);
```

### 5. 同步到主机

开始动态渲染，绑定极值缓冲执行绘制。结束后用屏障将片元阶段的着色器写入开放给主机读取。下一步在呈现后的回调中访问映射指针。 [Demo.cpp · L135–150](Demo.cpp#L135-L150)

### 6. 推导几何期望值

从半径 0.34 得到直径 0.68，乘以高度再除以宽度就换回横向归一化单位。椭圆额外乘 1.62，最大跨度限制为 1。与实测偏差小于 0.014 时通过。 [Demo.cpp · L155–163](Demo.cpp#L155-L163)

```cpp
auto* values = static_cast<float*>(m_Bounds->mapped);
float span = values[1] - values[0];
float expected = (m_Mode == 1 ? 1.62f : 1.f) * .68f * m_Extent.height / m_Extent.width;
if (expected > 1)
{
    expected = 1;
}
m_Matched = std::abs(span - expected) < .014f;
m_Stats = "Width " + std::to_string(span) + " / GPA blocks " + std::to_string(m_Blocks);
```

## 动手验证

在左上角用 `Mode` 切换 `Disc`、`Ellipse`、`Diamond`。

切换圆、椭圆与菱形。每帧将读回的水平跨度与几何公式比较，面板给出归一化宽度。只读取性能块属性，不改变 GPU 时钟或启动跟踪。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Disc` | Width 0.382031 / GPA blocks 38 |
| `Ellipse` | Width 0.619531 / GPA blocks 38 |
| `Diamond` | Width 0.380469 / GPA blocks 38 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　1280×720 下圆和菱形的理论宽度同为 0.3825，椭圆为 0.61965。对照三档的实际值。菱形尖端落在离散像素中心之间，读数可以和圆略有差异，二者面积也不同。

**排查方法**　若三档宽度都接近 1，检查原子更新是否被放在丢弃之前。若宽度只增不减，检查每帧初始值。GPA 的 38 是本次设备返回的性能块数量，不能当作片元数或耗时。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 154_FragmentBounds
.\build\examples\Release\154_FragmentBounds.exe
python tools/validate_examples.py --only 154 --exercise --frames 7 --capture
```

主要接口为 `AMD fragment tests / EXT atomic float2`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 指定驱动枚举与外部计算队列](../153_DriverInterop/README.md) · [下一例 · 按实例配置验证层与调试消息](../155_LayerSettings/README.md)
