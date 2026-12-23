# 120 描述符堆与按索引推送数据

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Heap.comp](../assets/shaders/120_DescriptorHeap/Heap.comp)

按驱动的对齐、描述符大小和保留区要求分配资源堆。直接写入一条存储图像和三条缓冲区描述符，使用无管线布局的堆管线及 vkCmdPushDataEXT 选择参数。

## 运行与观察

切换调色方案，观察同一个堆中被选中的缓冲区索引。与83号对比两套描述符接口的资源定位方式。

模式包括 `Mint`、`Ultraviolet`、`Amber`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 120_DescriptorHeap
.\build\examples\Release\120_DescriptorHeap.exe
python tools/validate_examples.py --only 120 --exercise --capture
```

主要接口为 `VK_EXT_descriptor_heap`。此例使用桌面版 Vulkan SDK 构建。
