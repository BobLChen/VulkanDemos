# 140 快门采样与带时间的射线

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Shutter.rgen](../assets/shaders/140_MotionBlur/Shutter.rgen) · [Light.rchit](../assets/shaders/140_MotionBlur/Light.rchit)

同一帧内模拟相机横移。用 traceRayMotionNV 给每条射线传入快门时间，最近命中着色器读取 gl_CurrentRayTimeNV 来改变光源方向。19 个实例使用静态变换。

![140_MotionBlur · Windows · NVIDIA GeForce RTX 4080 · `Shutter open`](../../preview/140_MotionBlur.png)

Windows · NVIDIA GeForce RTX 4080 · `Shutter open`

## 工作原理

一张有曝光时间的照片可以近似为多个时刻的颜色平均。这里固定场景几何，在快门区间内横移相机并改变光照。即使暂停帧间动画，单帧内仍会发射多个不同时间的射线。这样可以将快门积分与连续播放造成的视觉变化分开观察。

**设备准备**　沿用 [101 号](../101_TracePipeline/README.md)的光追管线，再启用 `rayTracingMotionBlur`。固定场景几何，在射线生成阶段追踪时间参数怎样改变相机采样位置。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L23) → [查询和启用特性](Demo.cpp#L26-L80) → [准备资源](Demo.cpp#L82-L87) → [录制命令](Demo.cpp#L150-L159)

## 实现步骤

### 1. 选择带时间的光追管线

在通用光追能力上增加运动模糊特性。创建管线时传入允许运动的标志，替换射线生成和最近命中两个阶段，未命中仍由 101 号的天空着色器处理。 [Demo.cpp · L82–87](Demo.cpp#L82-L87)

### 2. 确认几何保持静止

共用场景先建立一份底层结构，再为各实例设置变换与自定义编号。这里的 19 个实例没有按快门时间插值。物体轮廓的相对位移来自相机原点变化。 [Rays.h · L102–122](../common/modern/Rays.h#L102-L122)

### 3. 构造相机基向量

以画面中心为原点计算像素平面坐标。由当前眼睛位置和注视点求前向量，再通过叉积得到右向量和上向量。每个像素的射线方向在本次快门区间内固定。 [Shutter.rgen · L19–25](../assets/shaders/140_MotionBlur/Shutter.rgen#L19-L25)

### 4. 沿快门时间积分

首尾两档仅取 t = 0 或 1。八采样档取八个等长区间的中点，沿相机右向量平移原点。每次发射都传入同一个用于计算位移的 t，累加返回颜色后除以样本数。 [Shutter.rgen · L27–35](../assets/shaders/140_MotionBlur/Shutter.rgen#L27-L35)

```glsl
int samples = pc.mode == 2 ? 8 : 1;
for (int i = 0; i < samples; ++i)
{
    float t = pc.mode == 2 ? (float(i) + .5) / 8. : float(pc.mode);
    vec3 origin = eye + r * (t - .5) * .92;
    traceRayMotionNV(scene, gl_RayFlagsOpaqueEXT, 255, 0, 0, 0, origin, .001, dir, 90., t, 0);
    sum += payload.rgb;
}
imageStore(image, xy, vec4(sum / float(samples), 1));
```

### 5. 在命中处使用射线时间

将三角形法线变换到世界空间并朝向观察侧。光源方向的 x 分量由 `gl_CurrentRayTimeNV` 驱动，因此同一物体在不同采样时刻的明暗也会改变。 [Light.rchit · L22–26](../assets/shaders/140_MotionBlur/Light.rchit#L22-L26)

```glsl
vec3 n = normalize(transpose(mat3(gl_WorldToObjectEXT)) * cross(c - a, b - a));
vec3 v = -gl_WorldRayDirectionEXT;
n = faceforward(n, -v, n);
vec3 sun = normalize(vec3(-1.1 + 1.6 * gl_CurrentRayTimeNV, .87, .34));
vec3 base = .56 + .42 * cos(vec3(.2, 2., 4.5) + float(gl_InstanceCustomIndexEXT) * .62);
```

### 6. 按像素发起追踪

本例的 `Record` 绑定管线与场景资源，向追踪命令传入着色器绑定表，一次追踪覆盖整张画布。每个像素的八次追踪都发生在射线生成着色器内部，主机无需重复提交八帧。 [Demo.cpp · L150–159](Demo.cpp#L150-L159)

## 动手验证

在左上角用 `Mode` 切换 `Shutter open`、`Shutter close`、`Eight time samples`。

先观察快门两端的视差和明暗，再观察八个时间样本平均后的拖影。这里演示相机与光照运动，不依赖运动实例结构。

本次 Windows 验证记录为 `Camera shutter / 19 static instances`。

**对照实验**　暂停动画，对照两端和积分结果。两端相机横向偏移为 −0.46 和 +0.46，八个中点从 1/16 到 15/16。观察靠近相机的轮廓，积分档会把多个位置的颜色混在一起。

**排查方法**　若画面只发生亮度变化，先检查 `origin` 是否随 t 移动。若只发生轮廓变化，检查最近命中阶段是否读取当前射线时间。该场景不能用来验证运动实例的变换插值。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 140_MotionBlur
.\build\examples\Release\140_MotionBlur.exe
python tools/validate_examples.py --only 140 --exercise --frames 7 --capture
```

主要接口为 `NV_ray_tracing_motion_blur`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 张量块解码与协作矩阵归约](../139_TensorDecode/README.md) · [下一例 · 光追库的稳定着色器组句柄](../141_RayLibrary/README.md)
