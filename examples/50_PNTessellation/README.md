# 50 PN 三角形曲面细分

[全部示例](../README.md) · [上一例](../49_SimpleTessellation/README.md) · [下一例](../51_Pick/README.md)

利用原始三角形的顶点和法线生成更平滑的曲面。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 50_PNTessellation
.\build\examples\Release\50_PNTessellation.exe
```

调整 Level0 和 Level1，重点比较角色头部和手臂的外轮廓，以及共享边上的连续性。

## 代码导读

在 [PNTessellationDemo.cpp](PNTessellationDemo.cpp) 中查看 `LoadAssets` 和 `Draw`。控制阶段构造 PN 曲面的控制数据，求值阶段根据细分坐标生成顶点并投影。使用线框可以直接观察生成的几何密度。

每个补丁的共享控制数据由一个调用写入。退化边的计算需要防止长度为零。

当前 CMake 在 Apple 平台跳过此目标。

## 关联文件

- [着色器 50_PNTessellation](../assets/shaders/50_PNTessellation/)
- [Simple.vert](../assets/shaders/50_PNTessellation/Simple.vert)、[Simple.frag](../assets/shaders/50_PNTessellation/Simple.frag)、[Simple.tesc](../assets/shaders/50_PNTessellation/Simple.tesc)、[Simple.tese](../assets/shaders/50_PNTessellation/Simple.tese)

## 单例验证

```powershell
python tools/validate_examples.py --only 50 --frames 12 --capture
```

检查 `build/validation/50_PNTessellation.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
