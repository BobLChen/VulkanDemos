# 20 用材质管理延迟着色

[全部示例](../README.md) · [上一例](../19_OptimizeDeferredShading/README.md) · [下一例](../21_Stencil/README.md)

在 19 号的渲染流程中使用 DVKMaterial 管理两条子通道管线。

![20 · 用材质管理延迟着色 · Windows](../../preview/20_Material.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![20 · 用材质管理延迟着色 · Android](../../preview/20_Material_Android.png)

</details>

## 工作原理

第 19 例解决了位置重建，本例继续整理 CPU 端的参数提交。材质把着色器接口、描述符和逐对象数据放到一起。几何阶段按网格写多组对象数据，照明阶段只需要一个覆盖屏幕的对象。

## 实现步骤

### 1. 使材质匹配子通道

几何材质配置两个颜色输出，分别承接底色和法线。照明材质选择子通道 1，它读前一阶段的附件并将最终颜色写入交换链。 [MaterialDemo.cpp · L459–495](MaterialDemo.cpp#L459-L495)

### 2. 先取得图像索引

拿到本帧实际使用的图像，再更新面板、相机和照明参数。后面要按这个索引绑定输入附件，不能随意选一张上帧的图。 [MaterialDemo.cpp · L335–350](MaterialDemo.cpp#L335-L350)

### 3. 按对象保存几何参数

`BeginFrame` 开始收集数据。每个网格使用一对 `BeginObject` 与 `EndObject`，依次写模型矩阵和观察投影块。记录时的对象顺序也决定后面的绑定编号。 [MaterialDemo.cpp · L351–359](MaterialDemo.cpp#L351-L359)

```cpp
m_Material0->BeginFrame();
for (int32 i = 0; i < m_Model->meshes.size(); ++i)
{
    m_Material0->BeginObject();
    m_Material0->SetLocalUniform("uboModel",    &(m_Model->meshes[i]->linkNode->GetGlobalMatrix()), sizeof(Matrix4x4));
    m_Material0->SetLocalUniform("uboViewProj", &m_ViewProjData,                                    sizeof(m_ViewProjData));
    m_Material0->EndObject();
}
m_Material0->EndFrame();
```

### 4. 装配全屏材质

给唯一的照明对象设置重建位置所需的参数和点光数组，再把本帧颜色、法线、深度视图作为输入附件交给材质。这些资源名与着色器声明逐一对应。 [MaterialDemo.cpp · L362–370](MaterialDemo.cpp#L362-L370)

```cpp
m_Material1->BeginFrame();
m_Material1->BeginObject();
m_Material1->SetLocalUniform("paramData", &m_VertFragParam, sizeof(AttachmentParamBlock));
m_Material1->SetLocalUniform("lightDatas",  &m_LightDatas,    sizeof(LightDataBlock));
m_Material1->SetInputAttachment("inputColor",  m_AttachsColor[bufferIndex]);
m_Material1->SetInputAttachment("inputNormal", m_AttachsNormal[bufferIndex]);
m_Material1->SetInputAttachment("inputDepth",  m_AttachsDepth[bufferIndex]);
m_Material1->EndObject();
m_Material1->EndFrame();
```

### 5. 使录制顺序匹配写入顺序

几何阶段用 `meshIndex` 选择参数。进入下一子通道后，切换材质并绑定它的对象 0，绘制全屏四边形，最后绘制界面。 [MaterialDemo.cpp · L557–575](MaterialDemo.cpp#L557-L575)

## 动手验证

切换 Index，观察中间附件和最终光照。与 19 号对照描述符绑定和每个对象参数的提交位置。

**对照实验**　假设房屋由 N 个网格组成，两个材质一帧分别完成 N 次和 1 次对象记录。用断点核对写入次数和绘制索引，切换 Index 后这个对应关系应保持不变。

**排查方法**　所有部件都跑到一个位置时检查是否反复绑定了对象 0。附件画面随机闪动时，沿 `bufferIndex` 追踪三个输入视图是否来自同一帧。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 20_Material
.\build\examples\Release\20_Material.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 20 --frames 12
```

## 关联文件

- [主程序](MaterialDemo.cpp)
- [着色器 20_Material](../assets/shaders/20_Material/)
- [obj.vert](../assets/shaders/20_Material/obj.vert)、[quad.vert](../assets/shaders/20_Material/quad.vert)、[obj.frag](../assets/shaders/20_Material/obj.frag)、[quad.frag](../assets/shaders/20_Material/quad.frag)
- [材质实现](../../Engine/Monkey/Demo/DVKMaterial.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 20 --frames 12 --capture
```

检查 `build/validation/20_Material.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Index`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 20 --exercise --frames 36 --logs build/validation/options
```
