# 8 封装顶点与索引缓冲

[全部示例](../README.md) · [上一例](../7_UniformBuffer/README.md) · [下一例](../9_LoadMesh/README.md)

将顶点布局、索引格式与上传操作收进专用缓冲类。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 8_OptimizeVertexIndexBuffer
.\build\examples\Release\8_OptimizeVertexIndexBuffer.exe
```

开启 AutoRotate，对比 6 号的结果。检查顶点位置和颜色在管线中的输入顺序。

## 代码导读

在 [Triangle.cpp](Triangle.cpp) 中查看 `CreateMeshBuffers` 和 `SetupCommandBuffers`。DVKVertexBuffer 根据属性列表描述顶点，DVKIndexBuffer 保存索引并参与绑定。绘制时由索引决定顶点复用顺序。

绘制数量使用索引个数。顶点数则等于顶点字节数除以单个顶点步长。

## 关联文件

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
