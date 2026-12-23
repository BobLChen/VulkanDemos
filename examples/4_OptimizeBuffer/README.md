# 4 统一缓冲区管理

[全部示例](../README.md) · [上一例](../3_DemoBase/README.md) · [下一例](../5_OptimizeCommandBuffer/README.md)

把三角形的内存分配、绑定和映射交给 DVKBuffer。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 4_OptimizeBuffer
.\build\examples\Release\4_OptimizeBuffer.exe
```

检查三角形是否稳定旋转。对照 3 号的缓冲创建函数，找出保留映射的矩阵缓冲和一次性的上传缓冲。

## 代码导读

在 [Triangle.cpp](Triangle.cpp) 中查看 `CreateUniformBuffers` 和 `Draw`。先按用途选择缓冲区标志和内存类型，再写入顶点、索引与矩阵。矩阵数据随帧变化，几何数据只需在初始化时上传。

缓冲区的逻辑长度由创建时的 size 决定。显存分配时附加的对齐空间不能算进有效数据。

## 关联文件

- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [缓冲封装](../../Engine/Monkey/Demo/DVKBuffer.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 4 --frames 12 --capture
```

检查 `build/validation/4_OptimizeBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
