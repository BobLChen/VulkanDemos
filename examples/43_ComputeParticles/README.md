# 43 计算粒子与顶点缓冲共享

[全部示例](../README.md) · [上一例](../42_OptimizeComputeShader/README.md) · [下一例](../44_ComputeRaytracing/README.md)

让计算着色器更新粒子，图形管线直接读取同一块缓冲绘制点。

![43 · 计算粒子与顶点缓冲共享 · Windows](../../preview/43_ComputeParticles.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![43 · 计算粒子与顶点缓冲共享 · Android](../../preview/43_ComputeParticles_Android.png)

</details>

## 工作原理

粒子更新和绘制共用同一块显存。计算阶段把它当作可写的存储缓冲，图形阶段把更新后的记录作为顶点输入。粒子初始分成四条旋臂，运动来自指针附近的排斥、速度阻尼和回到初始位置的回复力。

## 实现步骤

### 1. 保留初始位置

用编号模 4 确定旋臂，再用随机半径和角度扰动形成疏密变化。位置的 XY 存当前坐标，ZW 保存原点。缓冲同时声明存储、顶点与传输目的用途。 [ComputeParticlesDemo.cpp · L158–188](ComputeParticlesDemo.cpp#L158-L188)

### 2. 传入控制量

把鼠标坐标或自动轨迹写进参数块。Count 同时控制计算的有效记录数与最终绘制点数。Range 控制作用强度，Drag 控制速度保留比例，Ease 控制回位比例。 [ComputeParticlesDemo.cpp · L101–129](ComputeParticlesDemo.cpp#L101-L129)

### 3. 保护末组与中心

每组 32×32 个调用。将工作组和组内编号展平，越过有效数量立即退出。用距离平方作分母并设置 0.0005 下限，避免极靠近指针时产生无界加速度。 [Particle.comp · L24–41](../assets/shaders/43_ComputeParticles/Particle.comp#L24-L41)

### 4. 更新速度和位置

负的距离系数让粒子沿离开中心的方向移动。先给速度加入这个变化，再乘 Drag，最后叠加当前位置到原点的差乘 Ease。把新位置和速度一起写回。 [Particle.comp · L43–54](../assets/shaders/43_ComputeParticles/Particle.comp#L43-L54)

```glsl
float t = atan(dy, dx);
vVel.x += dist * cos(t);
vVel.y += dist * sin(t);

vVel.x *= drag;
vVel.y *= drag;

vPos.x += (vVel.x + (vPos.z - vPos.x) * ease);
vPos.y += (vVel.y + (vPos.w - vPos.y) * ease);

inVertex.particles[globalIndex].position = vPos;
inVertex.particles[globalIndex].velocity = vVel;
```

### 5. 建立读写依赖

派发前处理上一轮顶点读取和写入，派发后明确从计算着色器写入转到顶点属性读取。这两道缓冲屏障让同一块内存可以反复切换用途。 [ComputeParticlesDemo.cpp · L285–328](ComputeParticlesDemo.cpp#L285-L328)

### 6. 画成点精灵

绑定更新完的粒子缓冲，以 Count 为顶点数量绘制。点的大小和亮度由图形阶段参数控制，无须为每粒重新上传顶点。 [ComputeParticlesDemo.cpp · L376–387](ComputeParticlesDemo.cpp#L376-L387)

## 动手验证

启用 Mouse 后让指针缓慢穿过旋臂。粒子会从指针附近散开，再逐渐回位。降低 Drag 看拖尾缩短，提高 Ease 看回位加快。

**对照实验**　将 Count 设为 1024 的整数倍再加 1，按 `向上取整(Count / 1024)` 算组数。再把 Drag 降到 0，速度项每帧被消掉，观察位置回复项是否仍然生效。

**排查方法**　运动中心出现飞散亮点时检查距离下限与参数量级。只有部分粒子更新时，核对派发组数、着色器边界和绘制点数是否来自同一计数。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 43_ComputeParticles
.\build\examples\Release\43_ComputeParticles.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 43 --frames 12
```

## 关联文件

- [主程序](ComputeParticlesDemo.cpp)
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
