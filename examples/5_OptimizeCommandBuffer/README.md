# 5 封装一次性传输命令

[全部示例](../README.md) · [上一例](../4_OptimizeBuffer/README.md) · [下一例](../6_ImageGUI/README.md)

将几何上传与反复执行的绘制命令分开，观察 DVKCommandBuffer 负责的工作。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 5_OptimizeCommandBuffer
.\build\examples\Release\5_OptimizeCommandBuffer.exe
```

观察三角形旋转，再对照 4 号的上传代码。确认临时缓冲在传输结束后才释放。

## 代码导读

在 [Triangle.cpp](Triangle.cpp) 中查看 `CreateMeshBuffers` 和 `Draw`。创建网格时用一次性命令复制顶点和索引，提交后等待栅栏。进入帧循环后只更新矩阵并复用绘制命令。

命令池必须与接收提交的队列族匹配。一次上传完成后，不必在每帧重新分配上传缓冲。

## 关联文件

- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [命令缓冲](../../Engine/Monkey/Demo/DVKCommand.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 5 --frames 12 --capture
```

检查 `build/validation/5_OptimizeCommandBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
