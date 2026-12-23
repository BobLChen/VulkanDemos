# 109 高通图像滤波与实际图块尺寸

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Qcom.frag](../assets/shaders/109_BoxFilter/Qcom.frag) · [Reference.frag](../assets/shaders/109_BoxFilter/Reference.frag)

高通路径先检查 RGBA8 的专用滤波位与最大核大小，创建图像处理采样器，调用 textureBoxFilterQCOM，同时查询动态渲染对应的图块尺寸。Windows 版逐纹素求均值，提供参考画面。

![109_BoxFilter · Windows · NVIDIA GeForce RTX 4080 · `1 x 1` · 参考画面](../../preview/109_BoxFilter.png)

Windows · NVIDIA GeForce RTX 4080 · `1 x 1` · 参考画面

<details>
<summary>查看 Android 真机截图</summary>

![109_BoxFilter · Android · Adreno 740 · 1 x 1](../../preview/109_BoxFilter_Android.png)

Android · Adreno 740 · 1 x 1

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 109 --exercise --frames 7 --logs build/validation/109-frame7
```

</details>

## 工作原理

方框滤波对一个矩形窗口中的纹素做等权平均。窗口越大，交替变化的细纹越容易相互抵消。本例在 Android 直接使用 QCOM 图像处理指令，Windows 逐个读取纹素求平均。手机还查询当前动态渲染配置下的图块尺寸，它与滤波核的大小描述不同的事物。

**设备准备**　Android 分别检查 `textureBoxFilter` 和 `tileProperties`，前者用于采样，后者用于观察渲染配置。Windows 走逐纹素求平均的参照路径。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L24) → [查询和启用特性](Demo.cpp#L27-L79) → [准备资源](Demo.cpp#L81-L142) → [录制命令](Demo.cpp#L144-L175)

## 实现步骤

### 1. 准备多种空间频率

生成不同格距的 256×256 棋盘，使用 RGBA8 上传。相邻细格颜色差很大，平均后会快速接近中间色。边缘采用钳制处理，以免窗口跨边界时引入另一侧的数据。 [Demo.cpp · L81–107](Demo.cpp#L81-L107)

### 2. 检查手机专用能力

同时确认最大窗口宽高至少为 8、图像格式具备方框滤波采样位。随后为采样器设置图像处理标志并加载移动着色器。桌面分支选择单独的参考实现，面板也会说明这一点。 [Demo.cpp · L108–128](Demo.cpp#L108-L128)

### 3. 指定采样窗口

按模式选择 1、4 或 8，使用同一组 UV 变换，将窗口的两个维度一并交给 `textureBoxFilterQCOM`。滑块改变观察范围，而窗口大小由 Mode 决定。 [Qcom.frag · L16–21](../assets/shaders/109_BoxFilter/Qcom.frag#L16-L21)

```glsl
void main()
{
    float size = pc.mode == 0 ? 1. : (pc.mode == 1 ? 4. : 8.);
    vec2 q = .5 + (uv - .5) * (.22 + .77 * pc.value) + vec2(.02 * sin(pc.time), 0.);
    color = textureBoxFilterQCOM(pattern, q, vec2(size));
}
```

### 4. 用循环验证平均的含义

从纹理坐标算出窗口左上角，逐项钳制到合法范围，从第零层读取颜色。将总和除以窗口面积。8×8 模式每次输出对应 64 次显式读取，可用来理解专用指令的计算目标。 [Reference.frag · L19–28](../assets/shaders/109_BoxFilter/Reference.frag#L19-L28)

```glsl
ivec2 start = ivec2(floor(q * 256.)) - size / 2;
vec3 sum = vec3(0.);
for (int y = 0; y < size; ++y)
{
    for (int x = 0; x < size; ++x)
    {
        sum += texelFetch(pattern, clamp(start + ivec2(x, y), ivec2(0), ivec2(255)), 0).rgb;
    }
}
color = vec4(sum / float(size * size), 1.);
```

### 5. 查询本次渲染的图块

在 Android 首帧，把实际附件、图像布局与渲染范围组成的 `VkRenderingInfo` 交给图块属性查询接口，然后用同一份信息开始绘制。Adreno 740 实测返回的 864×864 是渲染图块尺寸。 [Demo.cpp · L146–174](Demo.cpp#L146-L174)

## 动手验证

在左上角用 `Mode` 切换 `1 x 1`、`4 x 4`、`8 x 8`。

切换三种核尺寸，最细密区域应先收敛到平均色。手机的面板显示 QCOM 路径和设备实际返回的图块尺寸。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `1 x 1` | Reference / explicit texel average | QCOM box / tile 864 x 864 |
| `4 x 4` | Reference / explicit texel average | QCOM box / tile 864 x 864 |
| `8 x 8` | Reference / explicit texel average | QCOM box / tile 864 x 864 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　在手机上暂停并保持观察范围不变，逐步增大窗口。先看最密的格子何时变平，再看大格子的边缘。桌面与手机可以比较趋势，偶数窗口的中心规则和采样实现可能造成个别像素差异。

**排查方法**　普通纹理采样可用并不保证支持专用方框滤波。移动端创建失败时分别核对最大窗口、格式特性和采样器标志。桌面显示 Reference 属于预期路径。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 109_BoxFilter
.\build\examples\Release\109_BoxFilter.exe
python tools/validate_examples.py --only 109 --exercise --frames 7 --capture
```

主要接口为 `Box filter / tile properties`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 子组内统一控制流与活跃线程](../108_SubgroupFlow/README.md) · [下一例 · 一次提交多组绘制与实际图元计数](../110_MultiDraw/README.md)
