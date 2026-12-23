# 94 管线编译反馈、工具及私有数据

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/94_PipelineFeedback/Main.comp)

查询图形工具，记录两次管线创建的有效耗时。第二次若驱动要求编译，就去掉快速失败标志再创建。把读回的私有数据标签送入着色器。

## 运行与观察

交替模式的两种颜色由管线标签决定。比较驱动反馈的耗时，面板明确标出是否发生重新编译。

模式包括 `Original`、`Cache probe`、`Tagged pipelines`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 94_PipelineFeedback
.\build\examples\Release\94_PipelineFeedback.exe
python tools/validate_examples.py --only 94 --exercise --capture
```

主要接口为 `pipelineCreationFeedback / privateData / toolingInfo`。Android 版通过设备能力检查后可从目录启动。
