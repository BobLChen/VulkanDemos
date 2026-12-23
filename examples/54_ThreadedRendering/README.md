# 54 多线程录制次级命令缓冲

[全部示例](../README.md) · [上一例](../53_SSAO/README.md) · [下一例](../55_PBR_DirectLighting/README.md)

将粒子绘制任务分给工作线程，最后由主命令缓冲执行。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 54_ThreadedRendering
.\build\examples\Release\54_ThreadedRendering.exe
```

观察粒子构成的运动角色。连续运行数秒再关闭窗口，检查画面是否持续变化以及线程能否退出。

## 代码导读

在 [ThreadedRenderingDemo.cpp](ThreadedRenderingDemo.cpp) 中查看 `ThreadRendering` 和 `RenderUI`。工作线程使用各自的命令池和次级命令缓冲。主线程等待本帧所有录制完成，再在同一个渲染通道中合并场景和界面。

线程间需要区分帧序号，并在销毁命令池前停止工作线程。同一命令池不能在多个线程上无保护地录制。

## 关联文件

- [着色器 54_ThreadedRendering](../assets/shaders/54_ThreadedRendering/)
- [obj.vert](../assets/shaders/54_ThreadedRendering/obj.vert)、[obj.frag](../assets/shaders/54_ThreadedRendering/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 54 --frames 12 --capture
```

检查 `build/validation/54_ThreadedRendering.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
