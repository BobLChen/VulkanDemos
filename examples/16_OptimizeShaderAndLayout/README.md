# 16 着色器反射与管线布局

[全部示例](../README.md) · [上一例](../15_Texture3D/README.md) · [下一例](../17_InputAttachments/README.md)

沿用 15 号的四视图调色场景，比较自动生成布局后的资源绑定流程。

![16 · 着色器反射与管线布局 · Windows](../../preview/16_OptimizeShaderAndLayout.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![16 · 着色器反射与管线布局 · Android](../../preview/16_OptimizeShaderAndLayout_Android.png)

</details>

## 工作原理

保持 15 号的四幅画面，改由 SPIR-V 反射生成管线布局。反射可以读出资源名称、集合号、绑定号和类型，但纹理具体装哪张图仍由程序决定。按名字写资源能把这两个问题拆开。

## 实现步骤

### 1. 建立四个程序

分别加载原图、调色、两种调试程序。它们复用相同网格，但每个片元程序声明的输入不完全相同，因此分别生成着色器对象。 [OptimizeShaderAndLayout.cpp · L144–166](OptimizeShaderAndLayout.cpp#L144-L166)

### 2. 反射模块

从各阶段的 SPIR-V 枚举输入、统一缓冲和采样图像，按各自类别提取绑定信息。合并阶段结果后，生成顶点输入信息和布局。 [DVKShader.cpp · L320–358](../../Engine/Monkey/Demo/DVKShader.cpp#L320-L358)

### 3. 按名分配与写入

原图只需要 `uboMVP` 和 `diffuseMap`。调色管线额外写入 `lutMap`。沿着这两组调用能直接对应到 15 号手工填写的描述符写入结构。 [OptimizeShaderAndLayout.cpp · L310–317](OptimizeShaderAndLayout.cpp#L310-L317)

```cpp
m_DescriptorSet0 = m_ShaderTexture->AllocateDescriptorSet();
m_DescriptorSet0->WriteBuffer("uboMVP", m_MVPBuffer);
m_DescriptorSet0->WriteImage("diffuseMap", m_TexOrigin);

m_DescriptorSet1 = m_ShaderLut->AllocateDescriptorSet();
m_DescriptorSet1->WriteBuffer("uboMVP", m_MVPBuffer);
m_DescriptorSet1->WriteImage("diffuseMap", m_TexOrigin);
m_DescriptorSet1->WriteImage("lutMap", m_Tex3DLut);
```

### 4. 补上调试数据

让调试程序也接收切片参数缓冲。区分声明和使用，左下片元读原图蓝通道，右下片元才用 `uboLutDebug.bias` 定位固定切片。 [OptimizeShaderAndLayout.cpp · L319–329](OptimizeShaderAndLayout.cpp#L319-L329)

### 5. 选用匹配的布局

建立四条图形管线时复用网格的顶点输入，把每个程序的管线布局传给相应的创建调用。绘制时同步切换视口、管线和描述符集。 [OptimizeShaderAndLayout.cpp · L332–352](OptimizeShaderAndLayout.cpp#L332-L352)

## 动手验证

改变 DebugLut 并与 15 号在相同切片位置比较。四个视口的内容和相对位置应一致。

**对照实验**　先只对照原图和调色两条管线，列出它们资源名的差集，应能找到三维纹理。再令 15、16 号使用相同的切片参数，比较右下格的颜色分布。

**排查方法**　只有一个视口异常时，把那组 `WriteImage`、`WriteBuffer` 中的字符串和对应 GLSL 声明逐字核对。着色器改名后还需重新编译正在加载的 SPIR-V。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 16_OptimizeShaderAndLayout
.\build\examples\Release\16_OptimizeShaderAndLayout.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 16 --frames 12
```

## 关联文件

- [主程序](OptimizeShaderAndLayout.cpp)
- [共享的复古色调查找表](../common/SepiaLut.h)
- [着色器 16_OptimizeShaderAndLayout](../assets/shaders/16_OptimizeShaderAndLayout/)
- [着色器反射](../../Engine/Monkey/Demo/DVKShader.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 16 --frames 12 --capture
```

检查 `build/validation/16_OptimizeShaderAndLayout.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
