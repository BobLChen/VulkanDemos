# 8 封装顶点与索引缓冲

[全部示例](../README.md) · [上一例](../7_UniformBuffer/README.md) · [下一例](../9_LoadMesh/README.md)

将顶点布局、索引格式与上传操作收进专用缓冲类。

![8 · 封装顶点与索引缓冲 · Windows](../../preview/8_OptimizeVertexIndexBuffer.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![8 · 封装顶点与索引缓冲 · Android](../../preview/8_OptimizeVertexIndexBuffer_Android.png)

</details>

## 工作原理

把顶点属性的顺序交给顶点缓冲对象保存，把索引类型、数量和实例数交给索引缓冲对象保存。创建管线和录制命令时都从同一份描述读取信息，可减少手写偏移与实际顶点不一致的问题。

## 实现步骤

### 1. 排列顶点

三个位置各跟随一组颜色，组成 6 个连续 float。索引数组使用 `uint16`，每个索引指向一整条顶点记录。 [Triangle.cpp · L416–424](Triangle.cpp#L416-L424)

### 2. 交给专用缓冲

先创建上传命令对象，再按位置、颜色的顺序传入属性枚举。两个工厂各自完成资源准备，临时命令可以在创建结束后释放。 [Triangle.cpp · L426–432](Triangle.cpp#L426-L432)

```cpp
    vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

    m_VertexBuffer = vk_demo::DVKVertexBuffer::Create(m_VulkanDevice, cmdBuffer, vertices, { VertexAttribute::VA_Position, VertexAttribute::VA_Color });
    m_IndexBuffer  = vk_demo::DVKIndexBuffer::Create(m_VulkanDevice, cmdBuffer, indices);

    delete cmdBuffer;
}
```

### 3. 配置管线

检查顶点输入状态使用的绑定描述和属性描述。顶点着色器的两个位置分别需要三分量向量，因此一个顶点的步幅是 24 字节。 [Triangle.cpp · L235–306](Triangle.cpp#L235-L306)

### 4. 绑定并绘制

分别调用两个缓冲的 `Bind`。背景使用不带索引的绘制，真正的三角形从索引缓冲对象读取 `indexCount` 与 `instanceCount`，最后叠加面板。 [Triangle.cpp · L179–189](Triangle.cpp#L179-L189)

## 动手验证

开启 AutoRotate，对比 6 号的结果。检查顶点位置和颜色在管线中的输入顺序。

**对照实验**　比较 6 号和本例命令录制处使用的数据来源。这里三个 16 位索引占 6 字节，传入绘制函数的索引数却是 3。保持顶点不动，交换两个索引可改变绕序。

**排查方法**　模型轮廓正常但颜色异常时，核对顶点数组、属性枚举顺序、着色器 location 三者。模型完全消失时再查索引类型、绘制数量与剔除方向。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 8_OptimizeVertexIndexBuffer
.\build\examples\Release\8_OptimizeVertexIndexBuffer.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 8 --frames 12
```

## 关联文件

- [主程序](Triangle.cpp)
- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [顶点缓冲](../../Engine/Monkey/Demo/DVKVertexBuffer.cpp) · [索引缓冲](../../Engine/Monkey/Demo/DVKIndexBuffer.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 8 --frames 12 --capture
```

检查 `build/validation/8_OptimizeVertexIndexBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 8 --exercise --frames 36 --logs build/validation/options
```
