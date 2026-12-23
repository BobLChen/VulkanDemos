# 125 呈现编号、等待和逐帧围栏

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Sweep.frag](../assets/shaders/125_PresentWait/Sweep.frag)

为每帧关联独立编号，用呈现围栏确认交换链图像相关资源可回收。另两档调用对应版本的等待接口。创建交换链前查询表面是否支持第二版编号和等待，缺失时明确提示并使用第一版。

## 运行与观察

观察雷达与逐帧递增的 ID。围栏表示资源的可回收性，等待接口关注呈现进度，二者不等价于屏幕实际发光时刻。

模式包括 `Fence`、`Present wait`、`Present wait 2`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 125_PresentWait
.\build\examples\Release\125_PresentWait.exe
python tools/validate_examples.py --only 125 --exercise --capture
```

主要接口为 `Present ID / wait 1 + 2 / swapchain maintenance`。此例使用桌面版 Vulkan SDK 构建。
