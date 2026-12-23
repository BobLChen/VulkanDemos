# 42 封装计算管线和描述符

[全部示例](../README.md) · [上一例](../41_ComputeShader/README.md) · [下一例](../43_ComputeParticles/README.md)

用 DVKCompute 重写 41 号的三个图像处理操作。

![42 · 封装计算管线和描述符 · Windows](../../preview/42_OptimizeComputeShader.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![42 · 封装计算管线和描述符 · Android](../../preview/42_OptimizeComputeShader_Android.png)

</details>

## 工作原理

将 41 号重复创建和绑定计算管线的代码交给 `DVKCompute`。封装只负责资源接口和命令录制，滤镜公式、工作组尺寸、输出图像的分配仍由示例决定。可以顺着反色滤镜验证两种实现是否等价。

## 实现步骤

### 1. 分配一一对应的目标

建立三个与原图尺寸匹配的计算输出，再按对比度、伽马、反色排列程序路径。数组下标同时决定写入目标与菜单项的映射。 [OptimizeComputeShaderDemo.cpp · L129–158](OptimizeComputeShaderDemo.cpp#L129-L158)

### 2. 用名字连接资源

每个程序先创建 `DVKShader` 再创建计算对象。给三个对象传入相同的 `inputImage`，分别给 `outputImage` 绑定当前目标。字符串必须与模块中保留的名称匹配。 [OptimizeComputeShaderDemo.cpp · L160–166](OptimizeComputeShaderDemo.cpp#L160-L166)

```cpp
for (int32 i = 0; i < 3; ++i)
{
    m_ComputeShaders[i]    = vk_demo::DVKShader::Create(m_VulkanDevice, shaderNames[i]);
    m_ComputeProcessors[i] = vk_demo::DVKCompute::Create(m_VulkanDevice, m_PipelineCache, m_ComputeShaders[i]);
    m_ComputeProcessors[i]->SetStorageTexture("inputImage", m_Texture);
    m_ComputeProcessors[i]->SetStorageTexture("outputImage", m_ComputeTargets[i]);
}
```

### 3. 展开封装

跟进 `BindDispatch`，可依次看到计算管线绑定、描述符绑定和派发。调用者传入的是工作组数，封装不会自动从图像宽高推算。 [DVKCompute.cpp · L162–167](../../Engine/Monkey/Demo/DVKCompute.cpp#L162-L167)

### 4. 批量提交

在同一条临时命令缓冲内循环派发三个独立任务，每个方向按 16 向上取整。录制完成后提交。滤镜切换时不需要重复做这些计算。 [OptimizeComputeShaderDemo.cpp · L169–177](OptimizeComputeShaderDemo.cpp#L169-L177)

### 5. 检查反色语义

在边界检查之后读取原颜色，三个颜色分量各自用一减去输入值，透明度沿用原值。这个公式能直接用作像素级对照。 [ColorInvert.comp · L9–17](../assets/shaders/42_OptimizeComputeShader/ColorInvert.comp#L9-L17)

## 动手验证

切换 Filter 的四个选项，与 41 号对应画面对照。检查原图、色彩反转和亮度层次。

**对照实验**　输入 (0.2, 0.4, 0.7, 0.6) 的反色应为 (0.8, 0.6, 0.3, 0.6)，允许八位量化误差。切换 41、42 号同一滤镜，检查右下角和角色衣服的高反差边缘。

**排查方法**　三个滤镜都显示最后一幅结果时，检查循环内输出图像下标。只有某一项出错时，先核对着色器文件顺序、资源名和菜单索引减一的关系。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 42_OptimizeComputeShader
.\build\examples\Release\42_OptimizeComputeShader.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 42 --frames 12
```

## 关联文件

- [主程序](OptimizeComputeShaderDemo.cpp)
- [着色器 42_OptimizeComputeShader](../assets/shaders/42_OptimizeComputeShader/)
- [ColorInvert.comp](../assets/shaders/42_OptimizeComputeShader/ColorInvert.comp)、[Contrast.comp](../assets/shaders/42_OptimizeComputeShader/Contrast.comp)、[Gamma.comp](../assets/shaders/42_OptimizeComputeShader/Gamma.comp)、[Texture.vert](../assets/shaders/42_OptimizeComputeShader/Texture.vert)、[Texture.frag](../assets/shaders/42_OptimizeComputeShader/Texture.frag)
- [计算管线](../../Engine/Monkey/Demo/DVKCompute.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 42 --frames 12 --capture
```

检查 `build/validation/42_OptimizeComputeShader.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Filter`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 42 --exercise --frames 36 --logs build/validation/options
```
