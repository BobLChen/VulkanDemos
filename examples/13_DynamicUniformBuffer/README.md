# 13 动态统一缓冲偏移

[全部示例](../README.md) · [上一例](../12_PushConstants/README.md) · [下一例](../14_TextureArray/README.md)

在一块缓冲中保存多份子网格参数，用动态偏移选取当前记录。

![13 · 动态统一缓冲偏移 · Windows](../../preview/13_DynamicUniformBuffer.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![13 · 动态统一缓冲偏移 · Android](../../preview/13_DynamicUniformBuffer_Android.png)

</details>

## 工作原理

动态统一缓冲把多个部件的数据按固定步幅放入大缓冲。描述符确定缓冲和单个对象的可读范围，绑定时附加的动态偏移决定本次读取哪个对象。颜色与模型矩阵大小不同，分别算步幅。

## 实现步骤

### 1. 计算对齐后的步幅

从设备读取 `minUniformBufferOffsetAlignment`，分别向上对齐模型块和颜色块。以网格数乘各自步幅分配数组，每个部件从对齐边界开始。 [DynamicUniformBuffer.cpp · L405–445](DynamicUniformBuffer.cpp#L405-L445)

### 2. 写描述符

模型和颜色两个动态绑定的基础偏移都从零开始，各自的范围覆盖一个数据块。相机块按普通统一缓冲写入，不占动态偏移数组中的位置。 [DynamicUniformBuffer.cpp · L268–298](DynamicUniformBuffer.cpp#L268-L298)

### 3. 编辑选中的颜色

用选中编号乘颜色步幅定位数据。控件修改该位置的 RGB 和 Alpha，其他部件保留各自的颜色。 [DynamicUniformBuffer.cpp · L122–142](DynamicUniformBuffer.cpp#L122-L142)

### 4. 同步两块数据

按模型步幅把各节点矩阵写到 CPU 数组，再更新模型缓冲、共享相机缓冲与颜色缓冲。读写两侧使用相同的对齐计算。 [DynamicUniformBuffer.cpp · L371–392](DynamicUniformBuffer.cpp#L371-L392)

### 5. 在绑定时选部件

构造两个以字节为单位的偏移。先放模型偏移，再放颜色偏移，顺序对应动态绑定的编号。绑定完成后再绘制这个网格。 [DynamicUniformBuffer.cpp · L227–235](DynamicUniformBuffer.cpp#L227-L235)

```cpp
for (int32 meshIndex = 0; meshIndex < m_Model->meshes.size(); ++meshIndex)
{
    uint32 dynamicOffsets[2] = {
        meshIndex * modelAlign,
        meshIndex * colorAlign
    };
    vkCmdBindDescriptorSets(m_CommandBuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline->pipelineLayout, 0, 1, &m_DescriptorSet, 2, dynamicOffsets);
    m_Model->meshes[meshIndex]->BindDrawCmd(m_CommandBuffers[i]);
}
```

## 动手验证

使用 Select Mesh 选择部件，改变 Mesh Color 和 Alpha，再选择另一个部件核对数据是否互相影响。

**对照实验**　假设设备要求 256 字节对齐，64 字节的模型块和 16 字节的颜色块各自占 256 字节步幅。下标 3 的两项动态偏移应该都是 768。用实际设备限制再算一次。

**排查方法**　只有第一个部件正确时，检查步幅是否使用了原始结构大小。改色导致物体跳动时，优先检查两个动态偏移的顺序与 `range` 的大小。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 13_DynamicUniformBuffer
.\build\examples\Release\13_DynamicUniformBuffer.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 13 --frames 12
```

## 关联文件

- [主程序](DynamicUniformBuffer.cpp)
- [着色器 13_DynamicUniformBuffer](../assets/shaders/13_DynamicUniformBuffer/)
- [obj.vert](../assets/shaders/13_DynamicUniformBuffer/obj.vert)、[obj.frag](../assets/shaders/13_DynamicUniformBuffer/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 13 --frames 12 --capture
```

检查 `build/validation/13_DynamicUniformBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）、`Select Mesh`（0 至 6）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 13 --exercise --frames 36 --logs build/validation/options
```
