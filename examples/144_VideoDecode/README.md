# 144 四种视频解码会话

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Profiles.frag](../assets/shaders/144_VideoDecode/Profiles.frag)

分别建立 H.264、H.265、AV1 和 VP9 的 8 位 4:2:0 会话。按编解码类型查队列族、输出格式及参考帧格式。启用内联查询和适用的内联参数，逐项分配并绑定驱动要求的会话内存。

## 运行与观察

面板显示最大编码尺寸、参考帧槽数、队列族、格式数量和会话内存。彩条是本例生成的测试图，绿条标记槽数。本例验证会话创建和内存绑定，不读取视频码流。

模式包括 `H264`、`H265`、`AV1`、`VP9`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 144_VideoDecode
.\build\examples\Release\144_VideoDecode.exe
python tools/validate_examples.py --only 144 --exercise --capture
```

主要接口为 `KHR_video_decode_queue / inline parameters`。此例使用桌面版 Vulkan SDK 构建。
