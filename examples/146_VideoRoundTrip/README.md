# 146 H.264 单帧编码、解码与误差图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Compare.frag](../assets/shaders/146_VideoRoundTrip/Compare.frag)

生成 256×144 的 NV12 图案。通过专用队列将单个 IDR 帧编码到码流缓冲区，读取有效字节数，再将同一段数据和内联参数交给解码队列。CPU 逐字节比较全部亮度与色度样本。

## 运行与观察

切换原图、解码图和绝对误差。Amount 控制误差放大倍率。必须同时获得成功状态、有效码流和不超过 12 的平均绝对误差，才能通过。

模式包括 `Source`、`Decoded`、`Absolute error`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 146_VideoRoundTrip
.\build\examples\Release\146_VideoRoundTrip.exe
python tools/validate_examples.py --only 146 --exercise --capture
```

主要接口为 `Vulkan Video / H.264 encode and decode`。此例使用桌面版 Vulkan SDK 构建。
