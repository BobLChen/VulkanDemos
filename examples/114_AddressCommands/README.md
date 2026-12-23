# 114 按设备地址复制、间接复制与调度

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Columns.comp](../assets/shaders/114_AddressCommands/Columns.comp)

直接模式指定一对地址范围，间接模式从缓冲区读取64条内存复制指令，再用带长度的设备地址调度计算着色器。每一帧在主机侧比对64个元素。

## 运行与观察

先比较前两档，再切到 Stripe shuffle 按不同地址排列重新组合色条。

模式包括 `Direct`、`Indirect`、`Stripe shuffle`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 114_AddressCommands
.\build\examples\Release\114_AddressCommands.exe
python tools/validate_examples.py --only 114 --exercise --capture
```

主要接口为 `Device address commands / copy memory indirect`。此例使用桌面版 Vulkan SDK 构建。
