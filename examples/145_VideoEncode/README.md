# 145 三种视频编码会话与质量等级

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Profiles.frag](../assets/shaders/145_VideoEncode/Profiles.frag)

创建 H.264、H.265 和 AV1 编码会话，按各自结构查询第 0 级质量偏好、反馈条目上限、帧内刷新掩码与量化图尺寸。设备声明支持时在会话上启用刷新模式和量化差值图。

## 运行与观察

每一行代表驱动公布的一个质量等级。柱长按序号排列，不能用来估计压缩率。面板同时显示会话绑定的显存。此例展示编码配置，不生成码流。

模式包括 `H264`、`H265`、`AV1`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 145_VideoEncode
.\build\examples\Release\145_VideoEncode.exe
python tools/validate_examples.py --only 145 --exercise --capture
```

主要接口为 `KHR_video_encode_queue / quality levels`。此例使用桌面版 Vulkan SDK 构建。
