# 52 高动态范围后处理

[全部示例](../README.md) · [上一例](../51_Pick/README.md) · [下一例](../53_SSAO/README.md)

串联场景颜色、亮度估计、高亮提取和模糊，最终映射到可显示的颜色范围。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 52_HDRPipeline
.\build\examples\Release\52_HDRPipeline.exe
```

切换 Debug 查看中间结果，再调整 Exposure 和 Intensity，比较蓝色与橙色发光区域。

## 代码导读

在 [HDRPipelineDemo.cpp](HDRPipelineDemo.cpp) 中查看 `SourcePass` 和 `LuminancePass`。先在高动态范围目标中绘制传送门，把亮度逐级缩小，再使用明亮区域生成泛光。最终合成根据曝光参数调整明暗。

亮度估计和模糊需要线性颜色。过早截断到显示范围会丢失高亮细节。

## 关联文件

- [着色器 52_HDRPipeline](../assets/shaders/52_HDRPipeline/)

## 单例验证

```powershell
python tools/validate_examples.py --only 52 --frames 12 --capture
```

检查 `build/validation/52_HDRPipeline.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 52 --exercise --frames 36 --logs build/validation/options
```
