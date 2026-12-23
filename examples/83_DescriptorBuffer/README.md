# 83 在显存中直接写入描述符

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Bloom.comp](../assets/shaders/83_DescriptorBuffer/Bloom.comp)

读取设备给出的布局尺寸、偏移和对齐。通过 vkGetDescriptorEXT 把图像与两个不同的常量缓冲区地址编码到两条记录中。

## 运行与观察

两朵光环的颜色和瓣数来自不同记录。切换时只改变绑定偏移，不重新分配或更新描述符集。

模式包括 `Coral`、`Abyss`、`Alternate`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 83_DescriptorBuffer
.\build\examples\Release\83_DescriptorBuffer.exe
python tools/validate_examples.py --only 83 --exercise --capture
```

主要接口为 `VK_EXT_descriptor_buffer`。此例使用桌面版 Vulkan SDK 构建。
