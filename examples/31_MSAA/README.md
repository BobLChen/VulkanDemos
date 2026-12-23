# 31 多重采样抗锯齿

[全部示例](../README.md) · [上一例](../30_SkinInstance/README.md) · [下一例](../32_FXAA/README.md)

观察多重采样如何改变密集线条的覆盖率。

![31 · 多重采样抗锯齿 · Windows](../../preview/31_MSAA.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![31 · 多重采样抗锯齿 · Android](../../preview/31_MSAA_Android.png)

</details>

## 工作原理

斜线在一个像素里可能只覆盖一小部分。单样本结果只能记录某个位置是否被覆盖，多重采样则在多个位置记录覆盖与深度，最后把颜色解析成一张可呈现的单样本图。密集的球面经线让这种差异容易被看见。

## 实现步骤

### 1. 制作测试几何

将球面按经纬角分段，依次生成线段两端的位置。靠近两极时多条线汇聚，赤道附近的斜线则更容易看见阶梯。两种路径复用同一批顶点。 [MSAADemo.cpp · L333–375](MSAADemo.cpp#L333-L375)

### 2. 选择公共采样数

颜色和深度支持的采样数是位集合。先按位与求交集，再从高到低检查，找不到更高档时使用单样本。设备上的实际值可从面板读取。 [MSAADemo.cpp · L378–405](MSAADemo.cpp#L378-L405)

### 3. 接上解析附件

多样本颜色与深度使用相同样本数。把单样本颜色附件作为 `pResolveAttachments` 的目标。几何写入多样本图后，通道会把解析结果送到单样本目标。 [MSAADemo.cpp · L152–212](MSAADemo.cpp#L152-L212)

### 4. 切换整套状态

切换 MSAA 时按顺序重建渲染通道、帧缓冲和材质。先变更通道再创建依赖它的对象，避免新管线与旧附件的样本数不匹配。 [MSAADemo.cpp · L308–319](MSAADemo.cpp#L308-L319)

```cpp
if (ImGui::Checkbox("MSAA", &m_MSAAEnable) ||
    ExerciseOption("MSAA", m_MSAAEnable))
{
    CreateRenderPass();
    CreateFrameBuffers();
    CreateMaterials();
}

if (m_MSAAEnable)
{
    ImGui::Text("MSAA:%d", int32(m_MSAACount));
}
```

### 5. 核对最后一次绘制

选中当前模式的线条材质。界面也在这个通道中绘制，因此调用界面绘制函数时同时告知采样数。验证时既要看线条，也要看文字是否正常。 [MSAADemo.cpp · L558–574](MSAADemo.cpp#L558-L574)

## 动手验证

反复切换 MSAA，比较球体两极和轮廓处的断线与阶梯。

**对照实验**　假设四个样本中只有一个被白线覆盖，另外三个是黑底。对线性颜色做平均后该像素约为 0.25。放大球体边缘，对比这种中间亮度对锯齿的影响。

**排查方法**　只在开启时触发校验错误，逐项比对多样本颜色、深度、光栅化状态与界面管线的采样数。解析目标仍应保持单样本。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 31_MSAA
.\build\examples\Release\31_MSAA.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 31 --frames 12
```

## 关联文件

- [主程序](MSAADemo.cpp)
- [早期版本的操作动画](../../preview/29_MSAA.gif)
- [着色器 31_MSAA](../assets/shaders/31_MSAA/)
- [obj.vert](../assets/shaders/31_MSAA/obj.vert)、[obj.frag](../assets/shaders/31_MSAA/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 31 --frames 12 --capture
```

检查 `build/validation/31_MSAA.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `MSAA`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 31 --exercise --frames 36 --logs build/validation/options
```
