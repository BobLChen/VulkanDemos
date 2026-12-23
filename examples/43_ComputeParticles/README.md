# 43 计算粒子与顶点缓冲共享

[全部示例](../README.md) · [上一例](../42_OptimizeComputeShader/README.md) · [下一例](../44_ComputeRaytracing/README.md)

让计算着色器更新粒子，图形管线直接读取同一块缓冲绘制点。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 43_ComputeParticles
.\build\examples\Release\43_ComputeParticles.exe
```

启用 Mouse 并移动指针，改变 Count 和 Drag。观察吸引中心、拖尾和点大小。

## 代码导读

在 [ComputeParticlesDemo.cpp](ComputeParticlesDemo.cpp) 中查看 `SetupComputeCommand` 和 `SetupGfxCommand`。粒子状态保存在兼具存储和顶点用途的缓冲中。每组启动 1024 个线程，按面板指定的粒子数分派，随后让顶点输入阶段读取写入结果。

同步的消费者是顶点输入阶段。最后一个工作组中超出有效粒子数的线程应提前结束。

## 关联文件

- [着色器 43_ComputeParticles](../assets/shaders/43_ComputeParticles/)
- [Particle.comp](../assets/shaders/43_ComputeParticles/Particle.comp)、[Particle.vert](../assets/shaders/43_ComputeParticles/Particle.vert)、[Particle.frag](../assets/shaders/43_ComputeParticles/Particle.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 43 --frames 12 --capture
```

检查 `build/validation/43_ComputeParticles.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Count`（104857、1048576）、`Mouse`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 43 --exercise --frames 36 --logs build/validation/options
```
