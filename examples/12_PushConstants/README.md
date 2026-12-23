# 12 逐网格推送常量

[全部示例](../README.md) · [上一例](../11_Texture/README.md) · [下一例](../13_DynamicUniformBuffer/README.md)

用推送常量传递小屋每个子网格的模型矩阵。

![12 · 逐网格推送常量 · Windows](../../preview/12_PushConstants.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![12 · 逐网格推送常量 · Android](../../preview/12_PushConstants_Android.png)

</details>

## 工作原理

房屋的每个部件有自己的模型矩阵，而这一帧的相机对所有部件相同。把相机放进共享的统一缓冲，只在每次绘制前把当前模型矩阵推入命令流，能用很少的绑定操作改变逐物体数据。

## 实现步骤

### 1. 分开两类数据

对照观察投影块与模型推送块。一个四阶矩阵由 16 个单精度数组成，共 64 字节。这里每次只替换一个部件的模型变换。 [PushConstants.cpp · L75–84](PushConstants.cpp#L75-L84)

### 2. 声明可见范围

在管线布局中添加一段推送常量范围，指定顶点阶段、起始偏移和结构大小。着色器声明与命令写入的范围必须匹配。 [PushConstants.cpp · L284–298](PushConstants.cpp#L284-L298)

### 3. 先推送再绘制

从网格所挂的节点取全局矩阵。把矩阵字节写到当前命令缓冲后立刻提交对应网格，再处理下一个节点。推送值会保留到下一次相关更新。 [PushConstants.cpp · L199–211](PushConstants.cpp#L199-L211)

```cpp
for (int32 meshIndex = 0; meshIndex < m_Model->meshes.size(); ++meshIndex)
{
    const Matrix4x4& globalMatrix = m_Model->meshes[meshIndex]->linkNode->GetGlobalMatrix();
    vkCmdPushConstants(
        m_CommandBuffers[i],
        m_PipelineLayout,
        VK_SHADER_STAGE_VERTEX_BIT,
        0,
        sizeof(ModelPushConstantBlock),
        &globalMatrix
    );
    m_Model->meshes[meshIndex]->BindDrawCmd(m_CommandBuffers[i]);
}
```

### 4. 组合变换

在顶点阶段同时读取相机块和推送块。模型矩阵先把部件带到全局空间，随后观察和投影矩阵把它送入裁剪空间，法线使用对应的逆转置。 [obj.vert · L5–26](../assets/shaders/12_PushConstants/obj.vert#L5-L26)

### 5. 重新录制变化的常量

旋转根节点会改变子节点的全局变换。推送命令在录制时已经取得矩阵的值，因此更新根节点后需要重新录制，单改 CPU 对象不会修改旧命令里的字节。 [PushConstants.cpp · L307–320](PushConstants.cpp#L307-L320)

## 动手验证

打开 AutoRotate，确认屋顶、墙体和底座作为整体移动。对照 13 号查看同类数据的另一种传递方式。

**对照实验**　给连续两次推送设断点，比较矩阵的平移列，再检查两次使用的相机缓冲。不同节点可有不同模型变换，但相机对两次绘制相同。

**排查方法**　各部件重叠时检查推送是否意外放在网格循环外。界面显示旋转开启而房屋不动时，沿根节点更新、全局矩阵读取和重录三步定位。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 12_PushConstants
.\build\examples\Release\12_PushConstants.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 12 --frames 12
```

## 关联文件

- [主程序](PushConstants.cpp)
- [着色器 12_PushConstants](../assets/shaders/12_PushConstants/)
- [obj.vert](../assets/shaders/12_PushConstants/obj.vert)、[obj.frag](../assets/shaders/12_PushConstants/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 12 --frames 12 --capture
```

检查 `build/validation/12_PushConstants.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 12 --exercise --frames 36 --logs build/validation/options
```
