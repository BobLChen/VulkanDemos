# 128 在同一颜色附件上读写

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Pattern.frag](../assets/shaders/128_AttachmentFeedback/Pattern.frag) · [Fold.frag](../assets/shaders/128_AttachmentFeedback/Fold.frag)

第一遍生成图案，第二遍将同一子资源同时绑定为纹理和颜色附件。屏障使第一遍写入对后续采样可见，第二遍把写入区域限制在右侧，并将整数取样坐标限制在左侧。动态命令只对颜色启用反馈。

## 运行与观察

左半屏保留源图，右侧分别显示镜像、万花筒与带扫描线的扭曲。反馈布局本身不会消除同一像素的并发读写冲突。

模式包括 `Mirror`、`Kaleidoscope`、`Scan lines`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 128_AttachmentFeedback
.\build\examples\Release\128_AttachmentFeedback.exe
python tools/validate_examples.py --only 128 --exercise --capture
```

主要接口为 `Attachment feedback loop / dynamic aspect`。此例使用桌面版 Vulkan SDK 构建。
