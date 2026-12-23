# 33 实例化绘制

[全部示例](../README.md) · [上一例](../32_FXAA/README.md) · [下一例](../34_SimpleShadow/README.md)

用单份网格和多条实例属性绘制大量模型，减少重复绑定。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 33_InstanceDraw
.\build\examples\Release\33_InstanceDraw.exe
```

降低 Instance 后观察相邻模型，再打开 AutoSpin。逐步增加实例数，检查分布和旋转是否连续。

## 代码导读

在 [InstanceDrawDemo.cpp](InstanceDrawDemo.cpp) 中查看 `UpdateAnim` 和 `Draw`。模型属性按顶点读取，位置与动画等实例参数按实例推进。同一个索引缓冲可被多次复用。

区分管线的顶点输入频率与实例输入频率。它们决定缓冲记录在何时前进。

## 关联文件

- [着色器 33_InstanceDraw](../assets/shaders/33_InstanceDraw/)
- [obj.vert](../assets/shaders/33_InstanceDraw/obj.vert)、[obj.frag](../assets/shaders/33_InstanceDraw/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 33 --frames 12 --capture
```

检查 `build/validation/33_InstanceDraw.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoSpin`（0、1）、`Instance`（1、20480）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 33 --exercise --frames 36 --logs build/validation/options
```
