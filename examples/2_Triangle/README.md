# 2 旋转的彩色三角形

[全部示例](../README.md) · [上一例](../1_HelloIMGUI/README.md) · [下一例](../3_DemoBase/README.md)

直接使用 Vulkan 创建一个可持续旋转的索引三角形，认识交换链与渲染通道的关系。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 2_Triangle
.\build\examples\Release\2_Triangle.exe
```

等待三角形旋转到侧面，再看它转回正面。观察三个顶点的颜色如何沿三角形内部连续过渡。

## 代码导读

在 [Triangle.cpp](Triangle.cpp) 中查看 `CreateRenderPass` 和 `Draw`。颜色和坐标来自同一组顶点。顶点阶段应用模型、观察和投影矩阵，片元阶段输出插值颜色。提交时等待图像获取信号量，再为当前图像发出呈现信号。

排查坐标方向时先看负高度视口，再看矩阵。每张交换链图像有自己的帧缓冲和渲染完成信号量。

## 关联文件

- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [三角形详解](Triangle.md) · [Vulkan 坐标系](NDC.md)

## 单例验证

```powershell
python tools/validate_examples.py --only 2 --frames 12 --capture
```

检查 `build/validation/2_Triangle.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
