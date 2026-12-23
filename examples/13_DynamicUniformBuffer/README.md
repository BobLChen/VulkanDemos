# 13 动态统一缓冲偏移

[全部示例](../README.md) · [上一例](../12_PushConstants/README.md) · [下一例](../14_TextureArray/README.md)

在一块缓冲中保存多份子网格参数，用动态偏移选取当前记录。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 13_DynamicUniformBuffer
.\build\examples\Release\13_DynamicUniformBuffer.exe
```

使用 Select Mesh 选择部件，改变 Mesh Color 和 Alpha，再选择另一个部件核对数据是否互相影响。

## 代码导读

在 [DynamicUniformBuffer.cpp](DynamicUniformBuffer.cpp) 中查看 `CreateUniformBuffers` 和 `SetupCommandBuffers`。把每条记录的占用空间向上对齐到设备要求。绘制不同子网格时复用描述符集，只改变动态偏移。

偏移按字节计算，必须满足 minUniformBufferOffsetAlignment。矩阵和颜色块可能具有不同步长。

## 关联文件

- [着色器 13_DynamicUniformBuffer](../assets/shaders/13_DynamicUniformBuffer/)
- [obj.vert](../assets/shaders/13_DynamicUniformBuffer/obj.vert)、[obj.frag](../assets/shaders/13_DynamicUniformBuffer/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 13 --frames 12 --capture
```

检查 `build/validation/13_DynamicUniformBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）、`Select Mesh`（0 至 6）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 13 --exercise --frames 36 --logs build/validation/options
```
