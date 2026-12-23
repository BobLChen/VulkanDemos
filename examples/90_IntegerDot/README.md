# 90 整数点积与四通道打包运算

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/90_IntegerDot/Main.comp)

把 RGB 与亮度系数打包成 4×8 位整数，使用 SPIR-V 的 OpUDot 累加通道乘积。面板单独标记设备是否报告硬件加速。

![90_IntegerDot · Windows · NVIDIA GeForce RTX 4080 · `Source`](../../preview/90_IntegerDot.png)

Windows · NVIDIA GeForce RTX 4080 · `Source`

<details>
<summary>查看 Android 真机截图</summary>

![90_IntegerDot · Android · Adreno 740 · Source](../../preview/90_IntegerDot_Android.png)

Android · Adreno 740 · Source

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 90 --exercise --frames 7 --logs build/validation/90-frame7
```

</details>

## 工作原理

整数点积可以把四对小整数相乘后一次求和。本例将 RGB 量化到无符号 8 位，再使用 54、183、19、0 作为四个权重。权重之和为 256，所以结果除以 255 × 256 就回到 0 至 1。整个过程保留了便于逐项复算的整数中间值。

**设备准备**　在 `EnableDeviceFeatures` 中找到 `shaderIntegerDotProduct`，再到 `Build` 中找加速属性。前者决定能否创建管线，后者只改变面板提示。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L16) → [查询和启用特性](Demo.cpp#L19-L35) → [准备资源](Demo.cpp#L37-L59) → [录制命令](Demo.cpp#L61-L70)

## 实现步骤

### 1. 区分可执行与硬件加速

创建管线前要求 `shaderIntegerDotProduct`。另查 `integerDotProduct4x8BitPackedUnsignedAccelerated`，只用它决定面板的说明文字。能运行该指令并不意味着一定报告专用加速能力。 [Demo.cpp · L47–59](Demo.cpp#L47-L59)

### 2. 连接计算输出

在 `Build` 中把画布写入存储图像绑定 0，并创建引用该布局的计算管线。`Record` 把图像切换到 GENERAL 布局，再绑定管线、描述符和推送常量。按 8×8 的局部尺寸向上取整计算组数并调用 `vkCmdDispatch`。这个示例的输入纹理由着色器根据坐标解析生成，不需要上传图片。 [Demo.cpp · L37–70](Demo.cpp#L37-L70)

### 3. 生成可比较的源颜色

通过 SPIR-V 指令声明引入无符号点积。以屏幕坐标和时间生成三通道渐变，再乘上同心环调制，既有饱和颜色也有明暗细节。 [Main.comp · L15–25](../assets/shaders/90_IntegerDot/Main.comp#L15-L25)

### 4. 打包并归一化

`packUnorm4x8` 将红色放在最低八位。权重也按相同顺序移位组合。第四通道和第四权重均为零。点积直接得到整数和，最后执行一次浮点除法。 [Main.comp · L26–29](../assets/shaders/90_IntegerDot/Main.comp#L26-L29)

```glsl
uint packed = packUnorm4x8(vec4(src, 0.));
uint weights = 54u | (183u << 8) | (19u << 16);
uint dot4 = udot(packed, weights, 0);
float gray = float(dot4) / (255. * 256.);
```

### 5. 对照三个输出

Source 保留量化前的颜色。Luma 把同一灰度写入三个通道。Heat map 以灰度为输入，在冷色和暖色之间平滑过渡，`Amount` 改变映射门限。 [Main.comp · L30–37](../assets/shaders/90_IntegerDot/Main.comp#L30-L37)

## 动手验证

在左上角用 `Mode` 切换 `Source`、`Luma`、`Heat map`。

观察彩色、灰度和热力图。热力图阈值受 Amount 控制。

本次 Windows 验证记录为 `4x8 dot accelerated`。

**对照实验**　用纯绿色做一次纸面验算。绿色量化为 255，点积为 46665，归一化后是 183/256，约 0.715。纯红约 0.211，纯蓝约 0.074。再观察图像中绿色占优的区域是否相对明亮。

**排查方法**　若蓝色的贡献反而很高，优先核对打包顺序与移位。若整体偏亮，检查分母用了 256 还是 255。这里展示的是一组近似亮度权重，未执行完整的色彩空间转换。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 90_IntegerDot
.\build\examples\Release\90_IntegerDot.exe
python tools/validate_examples.py --only 90 --exercise --frames 7 --capture
```

主要接口为 `shaderIntegerDotProduct / OpUDot`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 子组循环移位与簇内交换](../89_SubgroupRotate/README.md) · [下一例 · 工作组共享内存清零与子组归约](../91_WorkgroupMemory/README.md)
