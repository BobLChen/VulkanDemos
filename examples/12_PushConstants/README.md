# 12 逐网格推送常量

[全部示例](../README.md) · [上一例](../11_Texture/README.md) · [下一例](../13_DynamicUniformBuffer/README.md)

用推送常量传递小屋每个子网格的模型矩阵。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 12_PushConstants
.\build\examples\Release\12_PushConstants.exe
```

打开 AutoRotate，确认屋顶、墙体和底座作为整体移动。对照 13 号查看同类数据的另一种传递方式。

## 代码导读

在 [PushConstants.cpp](PushConstants.cpp) 中查看 `CreatePipelines` 和 `SetupCommandBuffers`。相机参数在绘制之间复用，模型矩阵则在对应的绘制命令前通过 vkCmdPushConstants 写入顶点阶段。

推送常量的偏移、大小和可见阶段要与管线布局及着色器声明一致。

## 关联文件

- [着色器 12_PushConstants](../assets/shaders/12_PushConstants/)
- [obj.vert](../assets/shaders/12_PushConstants/obj.vert)、[obj.frag](../assets/shaders/12_PushConstants/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 12 --frames 12 --capture
```

检查 `build/validation/12_PushConstants.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 12 --exercise --frames 36 --logs build/validation/options
```
