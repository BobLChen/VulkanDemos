# 137 SPIR-V 常量数据与字节寻址

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Palette.comp.spvasm](../assets/shaders/137_ConstantData/Palette.comp.spvasm) · [Main.comp](../assets/shaders/137_ConstantData/Main.comp)

第一遍是手写 SPIR-V。OpConstantDataKHR 内嵌八个颜色值，OpRawAccessChainNV 按字节步长定位存储缓冲区，调试编译单元向前引用源文件记录。第二遍由 GLSL 消费同一缓冲区。

## 运行与观察

切换条带、方砖和波纹查看颜色查找表的不同索引方式。自动测试用 CPU 逐项核对全部八个原始字。

模式包括 `Stripes`、`Tiles`、`Waves`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 137_ConstantData
.\build\examples\Release\137_ConstantData.exe
python tools/validate_examples.py --only 137 --exercise --capture
```

主要接口为 `ConstantDataKHR / RawAccessChainNV / forward references`。此例使用桌面版 Vulkan SDK 构建。
