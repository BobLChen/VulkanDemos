# 61 CPU 光线追踪与纹理展示

[全部示例](../README.md) · [上一例](../60_DepthPeeling/README.md) · [下一例](../62_RTXRayTracingBasic/README.md)

在 CPU 上计算球体和地面的反射，再通过 Vulkan 上传和显示图像。

![61 · CPU 光线追踪与纹理展示 · Windows](../../preview/61_CPURayTracing.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![61 · CPU 光线追踪与纹理展示 · Android](../../preview/61_CPURayTracing_Android.png)

</details>

## 工作原理

这里在 CPU 上一次算完所有像素，Vulkan 负责上传并显示结果。每个像素发出多条略有不同的射线。与球体相交后，由材质选择新的散射方向，沿途颜色逐次衰减，未命中时取天空渐变作为辐射来源。

## 实现步骤

### 1. 定义材质与场景

中间球使用漫反射，两侧球使用不同颜色的金属。把半径 100 的球心放在 Y 为 −100.5 的位置，它的最高点恰好为 −0.5，接触三个半径 0.5 的小球。 [CPURayTracingDemo.cpp · L81–90](CPURayTracingDemo.cpp#L81-L90)

### 2. 生成相机样本

在像素范围内加入随机偏移，经逆投影和逆观察变换得到单位射线。每个像素发 10 条相机射线，最多允许 25 层递归，最后除以实际样本数。 [RayTracing.cpp · L59–73](RayTracing.cpp#L59-L73)

### 3. 解射线与球的交点

代入球面方程后得到一元二次方程。先检查判别式，再优先尝试近根，必要时换成远根。若射线从内部出发，法线方向也要相应翻转。 [RayTracing.cpp · L11–34](RayTracing.cpp#L11-L34)

### 4. 按材质生成下一条射线

漫反射沿法线附近随机散射。金属先按法线做镜面反射，再按粗糙度加入扰动。地面粗糙度为零，适合看清球体倒影。 [Material.cpp · L17–35](Material.cpp#L17-L35)

### 5. 限制递归并累积贡献

若命中且还有预算，就把衰减颜色乘下一段射线返回的颜色。用完预算或散射失败时终止。未命中则按方向高度在暖色和天蓝之间插值。 [RayTracing.cpp · L90–116](RayTracing.cpp#L90-L116)

### 6. 等待扫描线再上传

每个任务写一行不同的 RGBA 区域。将所有行交给线程池，在 `WaitIdle` 返回后创建二维纹理，避免上传一张仍有工作线程正在写入的图片。 [CPURayTracingDemo.cpp · L99–107](CPURayTracingDemo.cpp#L99-L107)

```cpp
TaskThreadPool pool;
const uint32 workers = MMath::Clamp<uint32>(std::thread::hardware_concurrency(), 1, HEIGHT);
pool.Create(workers);
for (auto& row : rows) {
    pool.AddTask(&row);
}
pool.WaitIdle();

m_Texture = vk_demo::DVKTexture::Create2D(rgba.data(), WIDTH * HEIGHT * 4, VK_FORMAT_R8G8B8A8_UNORM, WIDTH, HEIGHT, m_VulkanDevice, cmdBuffer);
```

## 动手验证

观察不同颜色球体与地面上的倒影。对照 44 号的计算着色器路径，区分求交位置和最终显示步骤。

**对照实验**　把每像素样本降到 1，再与 10 样本的金属球边缘和漫反射区域比较。记录从启动到出现图像的耗时。显示阶段反复采样同一纹理，窗口帧率无法衡量 CPU 追踪速度。

**排查方法**　横向缺行时检查每个任务的行首地址和完成等待。球体出现暗斑时检查是否重复命中自身，以及交点测试对过小正距离的处理。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 61_CPURayTracing
.\build\examples\Release\61_CPURayTracing.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 61 --frames 12
```

## 关联文件

- [主程序](CPURayTracingDemo.cpp)
- [着色器 61_CPURayTracing](../assets/shaders/61_CPURayTracing/)
- [Texture.vert](../assets/shaders/61_CPURayTracing/Texture.vert)、[Texture.frag](../assets/shaders/61_CPURayTracing/Texture.frag)
- [光线求交](RayTracing.cpp) · [材质](Material.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 61 --frames 12 --capture
```

检查 `build/validation/61_CPURayTracing.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
