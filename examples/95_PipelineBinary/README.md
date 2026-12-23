# 95 捕获、导出和重建管线二进制

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/95_PipelineBinary/Main.comp)

捕获真实管线，将所有分片分别导出为键与数据，在同一设备重新导入并创建第二条管线。另用模块标识符尝试无编译查找，未命中时回到已导入管线。

## 运行与观察

暂停动画检查前两档画面是否相同。观察本机二进制大小以及标识符是否命中，数据不会写入磁盘。

模式包括 `Source`、`Imported`、`Identifier lookup`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 95_PipelineBinary
.\build\examples\Release\95_PipelineBinary.exe
python tools/validate_examples.py --only 95 --exercise --capture
```

主要接口为 `VK_KHR_pipeline_binary / shader module identifier`。此例使用桌面版 Vulkan SDK 构建。
