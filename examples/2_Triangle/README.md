# 2 旋转的彩色三角形

[全部示例](../README.md) · [上一例](../1_HelloIMGUI/README.md) · [下一例](../3_DemoBase/README.md)

直接使用 Vulkan 创建一个可持续旋转的索引三角形，认识交换链与渲染通道的关系。

![2 · 旋转的彩色三角形 · Windows](../../preview/2_Triangle.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![2 · 旋转的彩色三角形 · Android](../../preview/2_Triangle_Android.png)

</details>

## 工作原理

从三个位置和三组单位 RGB 属性出发，顶点阶段负责摆放三角形，光栅器在内部插值属性。每个片元收到的三个分量同时代表它对三个顶点的权重。利用这一点，可以一边插值配色，一边计算轮廓。

## 实现步骤

### 1. 定义几何

按位置、颜色交错存入三个顶点，再写入索引。画面只需要一个三角形，保留索引缓冲是为了和接下来的网格例子使用同一套绘制方式。 [Triangle.cpp · L726–750](Triangle.cpp#L726-L750)

### 2. 描述顶点输入

把两个三分量属性的偏移、步幅和着色器位置逐项对齐。位置从第一个浮点数开始，颜色跳过三个浮点数。图元装配选择三角形列表。 [Triangle.cpp · L473–535](Triangle.cpp#L473-L535)

### 3. 更新矩阵

每帧以秒为单位累加绕上方向的转角，再更新统一缓冲。投影、观察、模型三矩阵按这个顺序左乘列向量，旋转只作用于前景。 [Triangle.cpp · L671–679](Triangle.cpp#L671-L679)

### 4. 区分两次绘制

先用非零首实例编号画全屏背景，再从实例 0 开始画带索引的三角形。顶点着色器检查 `gl_InstanceIndex`，背景分支通过顶点编号合成全屏坐标。 [Triangle.cpp · L220–228](Triangle.cpp#L220-L228)

```cpp
vkCmdSetScissor(m_CommandBuffers[i], 0, 1, &scissor);
vkCmdBindDescriptorSets(m_CommandBuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS, m_PipelineLayout, 0, 1, &m_DescriptorSet, 0, nullptr);
vkCmdBindPipeline(m_CommandBuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
vkCmdBindVertexBuffers(m_CommandBuffers[i], 0, 1, &m_VertexBuffer.buffer, offsets);
vkCmdBindIndexBuffer(m_CommandBuffers[i], m_IndicesBuffer.buffer, 0, VK_INDEX_TYPE_UINT16);
// Positive firstInstance selects the calibration grid behind the mesh.
vkCmdDraw(m_CommandBuffers[i], 3, 1, 0, 2);
vkCmdDrawIndexed(m_CommandBuffers[i], m_IndicesCount, 1, 0, 0, 0);
vkCmdEndRenderPass(m_CommandBuffers[i]);
```

### 5. 生成细边

将插值权重除以其屏幕导数宽度，取最小分量估计离最近边的像素距离。颜色矩阵把三个基向量映射为珊瑚、青绿和蓝紫，平滑过渡只影响边缘。 [triangle.frag · L24–35](../assets/shaders/2_Triangle/triangle.frag#L24-L35)

```glsl
void main()
{
    if (grid != 0) {
        outFragColor = vec4(chart(inColor.xy), 1.0);
        return;
    }
    // Unit RGB vertex attributes double as perspective-correct barycentric weights.
    vec3 weights = inColor / max(fwidth(inColor), vec3(0.00001));
    float edge = min(min(weights.x, weights.y), weights.z);
    vec3 ink = mat3(vec3(1.0, 0.40, 0.21), vec3(0.05, 0.94, 0.84), vec3(0.30, 0.28, 1.0)) * inColor;
    outFragColor = vec4(mix(vec3(0.94, 1.0, 1.0), ink, smoothstep(0.25, 1.65, edge)), 1.0);
}
```

### 6. 提交与呈现

等待获取图像的信号量，把当前图像对应的命令缓冲放入图形队列。栅栏确认提交完成后再呈现。这里显式等待便于理解一帧的完整顺序。 [Triangle.cpp · L139–169](Triangle.cpp#L139-L169)

## 动手验证

等待三角形旋转到侧面，再看它转回正面。观察三个顶点的颜色如何沿三角形内部连续过渡。

**对照实验**　暂时把转速改成 0，找到正面三角形的中心。三个权重都接近三分之一，中心色应接近三种端点颜色的平均值。恢复 90 度每秒后，一整圈约需 4 秒。

**排查方法**　背景出现而前景消失时，先排除恰好转到侧面的情形，再看索引数、首实例编号和矩阵绑定。三个角颜色错位通常是第二个属性的字节偏移有误。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 2_Triangle
.\build\examples\Release\2_Triangle.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 2 --frames 12
```

## 关联文件

- [主程序](Triangle.cpp)
- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [三角形详解](Triangle.md) · [Vulkan 坐标系](NDC.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 2 --frames 12 --capture
```

检查 `build/validation/2_Triangle.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
