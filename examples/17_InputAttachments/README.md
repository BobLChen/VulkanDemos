# 17 输入附件与子通道

[全部示例](../README.md) · [上一例](../16_OptimizeShaderAndLayout/README.md) · [下一例](../18_DeferredShading/README.md)

在一次渲染通道内生成多个附件，再从当前像素读取它们。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 17_InputAttachments
.\build\examples\Release\17_InputAttachments.exe
```

在 Attachment 中切换 Color、Depth 和 Normal。在深度模式下改变 Z-Near 与 Z-Far，观察明暗分布。

## 代码导读

在 [InputAttachments.cpp](InputAttachments.cpp) 中查看 `CreateAttachments` 和 `CreateRenderPass`。第一个子通道绘制小屋并写入颜色、法线和深度。第二个子通道使用 subpassLoad 读取附件，选择一项输出到交换链。

输入附件适合读取当前像素。需要跨像素卷积时可继续看 24 号的离屏采样。

## 关联文件

- [着色器 17_InputAttachments](../assets/shaders/17_InputAttachments/)
- [obj.vert](../assets/shaders/17_InputAttachments/obj.vert)、[quad.vert](../assets/shaders/17_InputAttachments/quad.vert)、[obj.frag](../assets/shaders/17_InputAttachments/obj.frag)、[quad.frag](../assets/shaders/17_InputAttachments/quad.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 17 --frames 12 --capture
```

检查 `build/validation/17_InputAttachments.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Attachment`（0、1、2）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 17 --exercise --frames 36 --logs build/validation/options
```
