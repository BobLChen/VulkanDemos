# 7 片元着色器的数值参数

[全部示例](../README.md) · [上一例](../6_ImageGUI/README.md) · [下一例](../8_OptimizeVertexIndexBuffer/README.md)

用统一缓冲控制黑白渐变带，观察参数与像素结果的对应关系。

![7 · 片元着色器的数值参数 · Windows](../../preview/7_UniformBuffer.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![7 · 片元着色器的数值参数 · Android](../../preview/7_UniformBuffer_Android.png)

</details>

## 工作原理

把二维区域中的每一行看成一段独立的渐变。左边界随高度做余弦摆动，右边界由斜率和截距控制。先把横坐标映射到两边界之间的比例，再用半个余弦周期让过渡两端变平。

## 实现步骤

### 1. 划分两个绑定

顶点阶段从绑定 0 读取变换矩阵，片元阶段从绑定 1 读取曲线参数。分别描述两个缓冲，避免改片元参数时重新组织变换数据。 [UniformBuffer.cpp · L379–400](UniformBuffer.cpp#L379-L400)

### 2. 初始化参数

把角频率、斜率参数、截距和填充成员按顺序放入同一块统一缓冲。默认 `k = 10`，高度从 0 走到 1，右边界横向只移动 0.1。 [UniformBuffer.cpp · L438–449](UniformBuffer.cpp#L438-L449)

### 3. 上传控件值

在每帧更新中把完整参数块复制到已映射内存。着色器的四个 float 与 CPU 侧排列一致，滑块的变化会作用到所有片元。 [UniformBuffer.cpp · L413–421](UniformBuffer.cpp#L413-L421)

### 4. 保证区间有效

右边界计算时给除数设下限。两条线交叉或重合时直接使用阶跃，正常区间才执行除法和余弦插值。这样两种边界情况都有确定结果。 [diffuse.frag · L15–24](../assets/shaders/7_UniformBuffer/diffuse.frag#L15-L24)

```glsl
float PreCompute(float omega, float k, float CutOff, float u, float v)
{
    float left = 0.36 * cos(omega * v) + 0.1;
    float right = v / max(k, 1e-5) + CutOff;
    if (right <= left) {
        return step(right, u);
    }
    float t = clamp((u - left) / (right - left), 0.0, 1.0);
    return 0.5 - 0.5 * cos(3.14159265 * t);
}
```

### 5. 显示等值线

用标量先混合深蓝和青色，再过渡到金色。把比例放大十倍取小数部分并测量它与半格的距离，结合屏幕导数得到平滑细线。 [diffuse.frag · L26–34](../assets/shaders/7_UniformBuffer/diffuse.frag#L26-L34)

## 动手验证

分别改变三个滑块。把 k 拖到零，再改变 cutoff 让边界相交，观察过渡区如何变化。

**对照实验**　固定一行，选两条边界的中点。归一化比例为 0.5，半余弦的输出也是 0.5。随后将 cutoff 降低，查看局部渐变何时变成硬边。

**排查方法**　画面突然成为大块纯色时先读当前行的左右边界。`k` 很小时右边界可能超出画布，这与参数没有上传的故障可以通过恢复默认值来区分。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 7_UniformBuffer
.\build\examples\Release\7_UniformBuffer.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 7 --frames 12
```

## 关联文件

- [主程序](UniformBuffer.cpp)
- [着色器 7_UniformBuffer](../assets/shaders/7_UniformBuffer/)
- [diffuse.vert](../assets/shaders/7_UniformBuffer/diffuse.vert)、[diffuse.frag](../assets/shaders/7_UniformBuffer/diffuse.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 7 --frames 12 --capture
```

检查 `build/validation/7_UniformBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
