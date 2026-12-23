# 3 提取公共渲染流程

[全部示例](../README.md) · [上一例](../2_Triangle/README.md) · [下一例](../4_OptimizeBuffer/README.md)

用 DemoBase 重现 2 号的画面，找出示例代码和引擎之间的职责边界。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 3_DemoBase
.\build\examples\Release\3_DemoBase.exe
```

与 2 号并排运行，观察顶点颜色和旋转方向。再比较两个 Draw 函数里的提交代码。

## 代码导读

在 [Triangle.cpp](Triangle.cpp) 中查看 `CreatePipelines` 和 `Draw`。模块创建三角形的缓冲、描述符与管线。窗口、交换链以及获取、提交和呈现的共用逻辑交给 DemoBase。

两例共用同一组着色器，适合单独研究 C++ 封装对资源生命周期的影响。

## 关联文件

- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 3 --frames 12 --capture
```

检查 `build/validation/3_DemoBase.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
