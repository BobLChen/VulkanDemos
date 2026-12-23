# 38 间接索引绘制

[全部示例](../README.md) · [上一例](../37_CascadedShadow/README.md) · [下一例](../39_OcclusionQueries/README.md)

用命令缓冲中的一组间接参数绘制地表上的成片树木。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 38_IndirectDraw
.\build\examples\Release\38_IndirectDraw.exe
```

核对面板上的 Supported，打开 Debug，调节阴影分区。观察树木分布与右上角的深度图集。

## 代码导读

在 [IndirectDrawDemo.cpp](IndirectDrawDemo.cpp) 中查看 `LoadAssets` 和 `UpdateCascade`。准备模型、实例和 VkDrawIndexedIndirectCommand 数组。支持 multiDrawIndirect 的设备可以一次读取多条命令，其他设备逐条提交。

间接参数的偏移和步长以字节计。树木与地面共用 37 号的级联计算，但使用各自的场景范围。

## 关联文件

- [着色器 38_IndirectDraw](../assets/shaders/38_IndirectDraw/)
- [级联与视锥计算](../common/ShadowCascades.h)

## 单例验证

```powershell
python tools/validate_examples.py --only 38 --frames 12 --capture
```

检查 `build/validation/38_IndirectDraw.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 38 --exercise --frames 36 --logs build/validation/options
```
