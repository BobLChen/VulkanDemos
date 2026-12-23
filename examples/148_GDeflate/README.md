# 148 GPU 解压与间接命令

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Rows.frag](../assets/shaders/148_GDeflate/Rows.frag)

构造一个固定霍夫曼码的 GDeflate 数据块。32 路各写入一个字面量和一组长度、距离，后续用直接或间接命令解压。格式依据 [GDeflate 位流说明](https://github.com/microsoft/DirectStorage/blob/main/GDeflate/GDeflate/README.md) 和 [RFC 1951](https://www.rfc-editor.org/rfc/rfc1951.html)。

## 运行与观察

所有路径都应画出相同的色带。每帧先把目的地填为 0xff，完成后逐字节检查 4128 个数据，防止上一帧的正确输出掩盖错误。

模式包括 `EXT direct`、`NV direct`、`EXT indirect`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 148_GDeflate
.\build\examples\Release\148_GDeflate.exe
python tools/validate_examples.py --only 148 --exercise --capture
```

主要接口为 `EXT_memory_decompression / NV_memory_decompression`。此例使用桌面版 Vulkan SDK 构建。
