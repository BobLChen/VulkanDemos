# 69 分块前向光照

[全部示例](../README.md) · [上一例](../68_RTXPathTracing/README.md) · [下一例](../70_SDFFont/README.md)

在屏幕分块内筛选可见灯光，让片元阶段只遍历本块的灯光列表。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 69_TileBasedForwardRendering
.\build\examples\Release\69_TileBasedForwardRendering.exe
```

在 Debug 中切换 None、Normal 和 Tile。关注灯光覆盖密集处，以及最上方和最右侧不足整块的区域。

## 代码导读

在 [TileBasedForwardRenderingDemo.cpp](TileBasedForwardRenderingDemo.cpp) 中查看 `PreDepthPass` 和 `SetupComputeCommand`。预深度阶段提供每个像素的深度。计算着色器为 16×16 像素块构造视锥，筛选点光源并写入索引。主绘制读取对应列表完成光照。

共享计数器的并发分配使用原子操作。每块最多保存 63 条灯光索引，片元读取的数量也必须受这个上限约束。

## 关联文件

- [着色器 69_TileBasedForwardRendering](../assets/shaders/69_TileBasedForwardRendering/)
- [lightCulling.comp](../assets/shaders/69_TileBasedForwardRendering/lightCulling.comp)、[depth.vert](../assets/shaders/69_TileBasedForwardRendering/depth.vert)、[obj.vert](../assets/shaders/69_TileBasedForwardRendering/obj.vert)、[depth.frag](../assets/shaders/69_TileBasedForwardRendering/depth.frag)、[obj.frag](../assets/shaders/69_TileBasedForwardRendering/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 69 --frames 12 --capture
```

检查 `build/validation/69_TileBasedForwardRendering.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1、2）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 69 --exercise --frames 36 --logs build/validation/options
```
