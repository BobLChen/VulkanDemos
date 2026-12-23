# 74 时间线信号量与同步 2

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Spectrum.comp](../assets/shaders/74_TimelineSubmission/Spectrum.comp) · [Scope.frag](../assets/shaders/74_TimelineSubmission/Scope.frag)

计算着色器生成 128 段合成波形。两次提交用同一个时间线信号量传递依赖，第二次在 COPY 阶段等待奇数值，然后用 CopyCommands2 把频谱交给片元阶段。

![74_TimelineSubmission · Windows · NVIDIA GeForce RTX 4080 · `Radial analyser`](../../preview/74_TimelineSubmission.png)

Windows · NVIDIA GeForce RTX 4080 · `Radial analyser`

<details>
<summary>查看 Android 真机截图</summary>

![74_TimelineSubmission · Android · Adreno 740 · Radial analyser](../../preview/74_TimelineSubmission_Android.png)

Android · Adreno 740 · Radial analyser

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 74 --exercise --frames 7 --logs build/validation/74-frame7
```

</details>

## 工作原理

先计算频谱，再复制到另一块缓冲，最后由片元阶段读取。三次访问构成两条不同的依赖。前两次分属两个提交，用同一时间线信号量的递增计数表示进度。复制和片元读取之间再用内存屏障明确写入的可见范围。这两次作业都提交给图形队列，观察重点是同步关系。

**设备准备**　从 [73 号](../73_DynamicRendering/README.md)的屏障向前追到提交。`timelineSemaphore` 决定能否以计数值表示进度，公共层已启用的 `synchronization2` 则用于 `vkQueueSubmit2` 和屏障。

按执行顺序阅读　[应用版本](Demo.cpp#L10-L17) → [查询和启用特性](Demo.cpp#L20-L44) → [准备资源](Demo.cpp#L48-L53) → [录制命令](Demo.cpp#L111-L117)

## 实现步骤

### 1. 创建可计数的信号量

先沿 [Record](Demo.cpp#L111-L117) 理清一次帧内的四步，再回到初始化。将 `VkSemaphoreTypeCreateInfo` 接到创建信息，选择时间线类型，初值为零。再分配两个命令缓冲，分别保存计算和复制命令，避免把两个阶段的进度混为一个值。 [Demo.cpp · L55–76](Demo.cpp#L55-L76)

### 2. 分离生产者与消费者

128 个频段各占一个 `vec4`，共 2048 字节。`m_Source` 兼作存储缓冲和复制源，`m_Samples` 兼作复制目标和片元读取源。两套描述符采用相同布局，绑定的缓冲不同。 [Demo.cpp · L78–109](Demo.cpp#L78-L109)

### 3. 合成频段数据

两个工作组各有 64 个调用，全局编号正好覆盖 128 项。前几个分量保存组合振幅与不同频率的波形，最后一项保存横坐标。输入由正弦函数合成，没有采集麦克风。 [Spectrum.comp · L19–23](../assets/shaders/74_TimelineSubmission/Spectrum.comp#L19-L23)

```glsl
uint id = gl_GlobalInvocationID.x;
float x = float(id) / 128.;
float wave = sin(x * 25.133 + pc.time * 2.0) + sin(43.98 * x - pc.time * 3.4) * .55;
float high = sin(157.08 * x - 4. * pc.time);
bins[id] = vec4(abs(wave + high * .32) * .44, wave * .46, high * .23, x);
```

### 4. 录制复制与读屏障

`vkCmdCopyBuffer2` 复制全部数据。在复制命令后把复制写连接到片元着色器的存储读取，这样随后绘图使用的是 `m_Samples` 中更新过的内容。 [Demo.cpp · L133–158](Demo.cpp#L133-L158)

### 5. 安排信号与等待

第 `f` 帧从零计数，计算完成发送 `2f+1`，复制在 COPY 阶段等待该值，完成后发送 `2f+2`。两个 `VkSubmitInfo2` 由一次 `vkQueueSubmit2` 送入队列。等待值来自第一个信号，等待阶段却要改为复制。 [Demo.cpp · L160–186](Demo.cpp#L160-L186)

### 6. 追踪一个具体提交

[计算命令](Demo.cpp#L119-L131) 写完后发出 1。第 0 帧的复制等待 1，第二项提交结束后计数达到 2。[主绘制](Demo.cpp#L206-L210) 绑定 `m_Consume`。[呈现后](Demo.cpp#L215-L225) 通过 `vkGetSemaphoreCounterValue` 读回计数，`CheckResult` 用帧号复算期望值。 [Demo.cpp · L180–185](Demo.cpp#L180-L185)

```cpp
auto wait = signals[0];
wait.stageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
submit[1].waitSemaphoreInfoCount = 1;
submit[1].pWaitSemaphoreInfos = &wait;
auto vkQueueSubmit2 = DeviceProc<PFN_vkQueueSubmit2>("vkQueueSubmit2");
MODERN_CHECK(vkQueueSubmit2(m_GfxQueue, 2, submit, VK_NULL_HANDLE));
```

### 7. 将同一批数据画成三种图

径向模式按极角选频段，柱状模式按水平坐标取振幅，双波形模式分别读取第二和第三分量。末端编号钳制到 127，避免越界。 [Scope.frag · L21–35](../assets/shaders/74_TimelineSubmission/Scope.frag#L21-L35)

## 动手验证

在左上角用 `Mode` 切换 `Radial analyser`、`Equalizer`、`Stereo waveform`。

观察面板中的时间线值，每帧应递增两次。测试会从设备读回计数器并核对最终偶数值。波形由 GPU 合成，无需音频输入。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Radial analyser` | Timeline 1 -> 2 |
| `Equalizer` | Timeline 3 -> 4 |
| `Stereo waveform` | Timeline 5 -> 6 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　用七帧验证命令查看日志。先手算第 5 帧（从零起）的信号值 11 和 12，再对照 `scene` 记录及最后的成功退出。改变显示模式只改变频段解释方式，不改变每帧加二的规则。

**排查方法**　计数停在奇数时先检查第二项等待的值是否恰好由第一项发出。计数正常却读到旧波形时，沿复制目标、片元描述符和复制后的读屏障逐项核对。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 74_TimelineSubmission
.\build\examples\Release\74_TimelineSubmission.exe
python tools/validate_examples.py --only 74 --exercise --frames 7 --capture
```

主要接口为 `vkQueueSubmit2 / vkCmdCopyBuffer2`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 动态渲染与分栏构图](../73_DynamicRendering/README.md) · [下一例 · 按设备地址遍历 GPU 粒子链](../75_BufferDeviceAddress/README.md)
