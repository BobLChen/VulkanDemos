# 123 设备分配清零与显存驻留优先级

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Pages.comp](../assets/shaders/123_PageableMemory/Pages.comp)

申请零初始化的本地内存，在写入前复制并检查所有256个字。对同一分配设置三档驻留优先级，并绘出随后实际写过的连续区间。

## 运行与观察

上方是初始零值检查和优先级请求。色块表示本帧写入内容，无法据此判断驱动是否真的换页。

模式包括 `Low priority`、`Balanced`、`High priority`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 123_PageableMemory
.\build\examples\Release\123_PageableMemory.exe
python tools/validate_examples.py --only 123 --exercise --capture
```

主要接口为 `Zero initialize / pageable device local memory`。此例使用桌面版 Vulkan SDK 构建。
