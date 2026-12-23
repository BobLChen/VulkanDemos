# 54 多线程录制次级命令缓冲

[全部示例](../README.md) · [上一例](../53_SSAO/README.md) · [下一例](../55_PBR_DirectLighting/README.md)

将粒子绘制任务分给工作线程，最后由主命令缓冲执行。

![54 · 多线程录制次级命令缓冲 · Windows](../../preview/54_ThreadedRendering.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![54 · 多线程录制次级命令缓冲 · Android](../../preview/54_ThreadedRendering_Android.png)

</details>

## 工作原理

CPU 可以让多个线程同时更新粒子并录制次级命令缓冲。主线程负责发布当前帧数据、等所有工作线程完成，再按顺序执行它们录好的命令。并行发生在 CPU 准备阶段，GPU 仍按提交的命令顺序工作。

## 实现步骤

### 1. 划分工作量

根据硬件并发度选择工作线程数，上限为 8。将角色网格的顶点拆给多个粒子批次，再把批次分配给工作线程，处理分配时的余数，避免漏掉末尾顶点。 [ThreadedRenderingDemo.cpp · L599–639](ThreadedRenderingDemo.cpp#L599-L639)

### 2. 隔离录制资源

每个线程拥有自己的命令池，每个交换链图像再配一条次级命令缓冲。这样多个线程不会同时操作同一个命令池，选择帧缓冲时也有对应的录制对象。 [ThreadedRenderingDemo.cpp · L652–675](ThreadedRenderingDemo.cpp#L652-L675)

### 3. 发布一帧任务

主线程在锁保护下更新帧状态、清零完成计数，通知所有线程开始。带谓词的等待只有在完成数等于工作线程数时才返回，避免提前提交未录完的命令。 [ThreadedRenderingDemo.cpp · L292–301](ThreadedRenderingDemo.cpp#L292-L301)

```cpp
UpdateAnimation(time, delta);

// Publish one generation. A wake-up alone does not start a frame.
{
    std::unique_lock<std::mutex> guard(m_FrameStartLock);
    m_ThreadDoneCount = 0;
    ++m_MainFrameID;
    m_FrameStartCV.notify_all();
    m_ThreadDoneCV.wait(guard, [this] { return m_ThreadDoneCount == m_Threads.size(); });
}
```

### 4. 在工作线程继承环境

根据帧编号判断是否有新工作，更新本线程的粒子系统。填写继承结构中的渲染通道与帧缓冲，使次级命令在主线程指定的通道中继续绘制。 [ThreadedRenderingDemo.cpp · L688–722](ThreadedRenderingDemo.cpp#L688-L722)

### 5. 上报录制完成

将分配到的批次逐个录入命令缓冲并结束录制。随后持锁增加完成数并通知主线程。粒子颜色来自更新后的生命期，暂停观察时能看到角色表面的采样点。 [ThreadedRenderingDemo.cpp · L746–758](ThreadedRenderingDemo.cpp#L746-L758)

### 6. 汇合绘制

主命令以执行次级命令的方式开始通道，按线程顺序执行本帧的各条命令，再执行独立的界面命令。退出时唤醒等待者并回收线程，之后才能释放它们使用的资源。 [ThreadedRenderingDemo.cpp · L528–538](ThreadedRenderingDemo.cpp#L528-L538)

## 动手验证

观察粒子构成的运动角色。连续运行数秒再关闭窗口，检查画面是否持续变化以及线程能否退出。

**对照实验**　断点观察一帧的发布编号和完成计数。若当前有 4 个工作线程，主线程要等四个完成通知对应的计数全部到齐，再执行四条场景次级命令和一条界面命令。

**排查方法**　偶尔少一片粒子时核对余数分配和帧编号。退出时卡住，检查等待谓词是否允许停止信号唤醒线程，以及回收线程前是否仍持有它需要的互斥锁。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 54_ThreadedRendering
.\build\examples\Release\54_ThreadedRendering.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 54 --frames 12
```

## 关联文件

- [主程序](ThreadedRenderingDemo.cpp)
- [早期版本的操作动画](../../preview/54_ThreadedRendering.gif)
- [着色器 54_ThreadedRendering](../assets/shaders/54_ThreadedRendering/)
- [obj.vert](../assets/shaders/54_ThreadedRendering/obj.vert)、[obj.frag](../assets/shaders/54_ThreadedRendering/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 54 --frames 12 --capture
```

检查 `build/validation/54_ThreadedRendering.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
