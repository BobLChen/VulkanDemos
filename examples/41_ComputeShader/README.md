# 41 计算着色器图像处理

[全部示例](../README.md) · [上一例](../40_QueryStatistics/README.md) · [下一例](../42_OptimizeComputeShader/README.md)

用独立的计算管线生成对比度、伽马和反色结果。

![41 · 计算着色器图像处理 · Windows](../../preview/41_ComputeShader.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![41 · 计算着色器图像处理 · Android](../../preview/41_ComputeShader_Android.png)

</details>

## 工作原理

计算着色器把图片当成二维数组，直接读写整数坐标对应的纹素。本例在初始化时生成三张滤镜结果，操作面板只切换显示对象。理解这条路径时要分清工作组数量、组内线程数量和图像的实际尺寸。

## 实现步骤

### 1. 为结果建立独立图像

保留原图，准备三张可由计算阶段写入的目标。每个滤镜都从同一张输入开始，所以先点对比度再点反色不会把两个效果串起来。 [ComputeShaderDemo.cpp · L156–191](ComputeShaderDemo.cpp#L156-L191)

### 2. 手工描述读写接口

声明两个存储图像绑定，创建描述符集布局和管线布局。为三个程序各分配一组，池中需要容纳六个存储图像描述符。绑定 0 为输入，绑定 1 为各自输出。 [ComputeShaderDemo.cpp · L194–247](ComputeShaderDemo.cpp#L194-L247)

### 3. 分发工作组

加载三个计算模块并建立管线。按宽、高分别加 15 后整除 16，保证最后一组覆盖边界。每组三维规模为 16×16×1，一次派发处理一张图。 [ComputeShaderDemo.cpp · L275–314](ComputeShaderDemo.cpp#L275-L314)

### 4. 限制写入范围

从全局调用编号得到像素坐标，先检查输入和输出尺寸，再读取颜色。减去 0.5、放大四倍、加回 0.5，让暗部更暗、亮部更亮，Alpha 保持不变。 [Contrast.comp · L9–18](../assets/shaders/41_ComputeShader/Contrast.comp#L9-L18)

```glsl
ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
if (any(greaterThanEqual(pixel, imageSize(inputImage))) ||
    any(greaterThanEqual(pixel, imageSize(outputImage)))) {
    return;
}
vec4 color     = imageLoad(inputImage, pixel);
float contrast = 4;
color = vec4(((color.rgb - vec3(0.5)) * contrast + vec3(0.5)), color.w);

imageStore(outputImage, pixel, color);
```

### 5. 只切换采样对象

当索引为 0 时绑定原图，其余选择对应 `targets[索引 - 1]`。显示阶段仍是普通图形绘制，滤镜实现不需要创建额外的场景网格。 [ComputeShaderDemo.cpp · L131–142](ComputeShaderDemo.cpp#L131-L142)

## 动手验证

在 Filter 中切换 Original、Contrast、Gamma 和 ColorInvert，检查画面的最右列和最下行。

**对照实验**　假设宽为 1001，需要 63 组，共覆盖 1008 列。最后 7 列的调用应直接返回。再选一个通道值为 0.6 的像素，Contrast 输出为 0.9，反色输出则为 0.4。

**排查方法**　右下角有黑边时先检查组数是否向下取整。出现跨图像的异常写入时，检查边界比较是否包含等于尺寸的情况，以及三组输出是否意外指向同一图像。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 41_ComputeShader
.\build\examples\Release\41_ComputeShader.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 41 --frames 12
```

## 关联文件

- [主程序](ComputeShaderDemo.cpp)
- [早期版本的操作动画](../../preview/41_ComputeShader.gif)
- [着色器 41_ComputeShader](../assets/shaders/41_ComputeShader/)
- [ColorInvert.comp](../assets/shaders/41_ComputeShader/ColorInvert.comp)、[Contrast.comp](../assets/shaders/41_ComputeShader/Contrast.comp)、[Gamma.comp](../assets/shaders/41_ComputeShader/Gamma.comp)、[Texture.vert](../assets/shaders/41_ComputeShader/Texture.vert)、[Texture.frag](../assets/shaders/41_ComputeShader/Texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 41 --frames 12 --capture
```

检查 `build/validation/41_ComputeShader.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Filter`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 41 --exercise --frames 36 --logs build/validation/options
```
