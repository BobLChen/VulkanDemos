# 45 计算着色器视锥剔除

[全部示例](../README.md) · [上一例](../44_ComputeRaytracing/README.md) · [下一例](../46_GeometryHouse/README.md)

用视锥平面筛选球体实例，并在第二个视角观察筛选结果。

![45 · 计算着色器视锥剔除 · Windows](../../preview/45_ComputeFrustum.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![45 · 计算着色器视锥剔除 · Android](../../preview/45_ComputeFrustum_Android.png)

</details>

## 工作原理

用一个包围球代表一个物体。视锥的六个平面都朝内时，只要球完整落到任一平面外侧，就可以跳过它。CPU 与计算着色器使用相同的判别式，区别在于由谁批量执行这些测试，以及谁读取结果。

## 实现步骤

### 1. 生成测试集

预留 262144 个球的模型变换。前 1024 个集中在场景附近，其余分布到更大的空间。这样大部分候选可以被快速排除，适合检查大批量剔除。 [ComputeFrustumDemo.cpp · L145–169](ComputeFrustumDemo.cpp#L145-L169)

### 2. 提取视锥平面

从当前相机矩阵取得六组平面系数。每组都除以法向量长度，常数项也要除以相同长度。完成归一化后带符号距离才能和世界空间半径直接比较。 [ComputeFrustumDemo.cpp · L403–453](ComputeFrustumDemo.cpp#L403-L453)

### 3. 在主机侧判断

取模型原点作为球心。逐平面计算 `dot(n, center) + w + radius`，有一项小于等于零就返回不可见。若打开 Compute，改为读取映射缓冲里对应记录的第一分量。 [ComputeFrustumDemo.cpp · L263–285](ComputeFrustumDemo.cpp#L263-L285)

### 4. 展开线程编号

每组 32×8 个调用，派发 32×32 组，刚好得到 262144 个候选编号。先做上界判断，再把六平面测试结果写成全 1 或全 0 的向量。 [Frustum.comp · L40–53](../assets/shaders/45_ComputeFrustum/Frustum.comp#L40-L53)

### 5. 回读计算结果

调度后插入内存屏障，将着色器写入开放给主机读取，等待提交完成后再访问映射内存。正式绘制仍在 CPU 侧筛选对象，这一点和 38 号的间接绘制不同。 [ComputeFrustumDemo.cpp · L323–332](ComputeFrustumDemo.cpp#L323-L332)

```cpp
m_ComputeProcessor->SetUniform("paramData", &m_FrustumParam, sizeof(FrustumParamBlock));
m_ComputeProcessor->BindDispatch(m_ComputeCommand->cmdBuffer, 32, 32, 1);

VkMemoryBarrier readback = {};
readback.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
readback.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
readback.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
vkCmdPipelineBarrier(m_ComputeCommand->cmdBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                     VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &readback, 0, nullptr, 0, nullptr);
m_ComputeCommand->Submit();
```

## 动手验证

切换 Compute，并改变主视角。对照两个区域中可见球体的范围，观察穿过视锥边界时的变化。

**对照实验**　设球半径 10，球心到某个平面的带符号距离为 −6，球仍有部分在内。改成 −11 则应剔除。固定相机切换 Compute，比较上下视图中的可见集合。

**排查方法**　只有视锥边缘不一致时检查平面归一化和等号条件。GPU 路径延迟或读到旧值时，检查屏障目标是主机读取，并确认提交已完成。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 45_ComputeFrustum
.\build\examples\Release\45_ComputeFrustum.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 45 --frames 12
```

## 关联文件

- [主程序](ComputeFrustumDemo.cpp)
- [着色器 45_ComputeFrustum](../assets/shaders/45_ComputeFrustum/)
- [Frustum.comp](../assets/shaders/45_ComputeFrustum/Frustum.comp)、[Solid.vert](../assets/shaders/45_ComputeFrustum/Solid.vert)、[Solid.frag](../assets/shaders/45_ComputeFrustum/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 45 --frames 12 --capture
```

检查 `build/validation/45_ComputeFrustum.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Compute`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 45 --exercise --frames 36 --logs build/validation/options
```
