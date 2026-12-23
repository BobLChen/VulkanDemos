# 82 着色器对象与二进制重用

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Spiral.comp](../assets/shaders/82_ShaderObjects/Spiral.comp) · [Cells.comp](../assets/shaders/82_ShaderObjects/Cells.comp)

直接绑定计算着色器对象。驱动返回第一段着色器的二进制，将它放入满足 16 字节对齐的内存并在同一设备上重新创建第三个对象。

## 运行与观察

第一和第三种模式使用不同来源的同一着色器，画面应一致。中间切换到另一段蜂窝着色器。

模式包括 `Spirals`、`Hex cells`、`Reloaded binary`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 82_ShaderObjects
.\build\examples\Release\82_ShaderObjects.exe
python tools/validate_examples.py --only 82 --exercise --capture
```

主要接口为 `VK_EXT_shader_object`。此例使用桌面版 Vulkan SDK 构建。
