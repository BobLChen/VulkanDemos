# 80 片元重心坐标与解析线框

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Prism.vert](../assets/shaders/80_Barycentrics/Prism.vert) · [Scene.frag](../assets/shaders/80_Barycentrics/Scene.frag)

直接读取三角形三个顶点的属性和无透视重心坐标，利用屏幕导数推算像素到边缘的距离。无需复制顶点或增加几何着色器。

![80_Barycentrics · Windows · NVIDIA GeForce RTX 4080 · `Porcelain`](../../preview/80_Barycentrics.png)

Windows · NVIDIA GeForce RTX 4080 · `Porcelain`

## 工作原理

三角形内任一点都可以用三个顶点的权重表示，权重之和为 1。靠近一条边时，对面顶点的权重趋近于 0。用权重除以它在屏幕上的局部变化量，就能估算离边缘还有多少像素。这样大三角形和小三角形可以使用近似一致的线宽。

**设备准备**　`fragmentShaderBarycentric` 让片元着色器直接取得三角形内的重心坐标。沿这三项权重找出边缘判据，再看顶点阶段省去了什么数据。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L18) → [查询和启用特性](Demo.cpp#L21-L48) → [准备资源](Demo.cpp#L50-L61) → [录制命令](Demo.cpp#L63-L87)

## 实现步骤

### 1. 启用片元重心坐标

附加 `VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR` 并检查对应功能位。[一次绘制](Demo.cpp#L81-L85) 发出 144 个实例，每个实例用 6 个顶点组成两片三角形，正好覆盖 16×9 个方格。 [Demo.cpp · L21–48](Demo.cpp#L21-L48)

### 2. 生成带扰动的网格

用实例号确定格子，用顶点号选角点。工整网格经正弦位移后产生不同的边长与角度，适合检验线宽。每个顶点还保留由其坐标计算的颜色。 [Prism.vert · L15–20](../assets/shaders/80_Barycentrics/Prism.vert#L15-L20)

### 3. 从权重恢复边线

`pervertexEXT` 让片元着色器拿到三个顶点的原始颜色。`gl_BaryCoordNoPerspEXT` 提供屏幕空间线性权重。`fwidth` 估计一个像素内的变化，分母设下限避免接近零时除法失稳。 [Scene.frag · L17–22](../assets/shaders/80_Barycentrics/Scene.frag#L17-L22)

```glsl
vec3 b = gl_BaryCoordNoPerspEXT;
vec3 distancePx = b / max(fwidth(b), vec3(.00001));
float edge =
    1. - smoothstep(.2, 1.1 + pc.value * 3., min(distancePx.x, min(distancePx.y, distancePx.z)));
vec3 face = tint[0] * b.x + tint[1] * b.y + tint[2] * b.z;
vec3 albedo = mix(face, tint[2], .66);
```

### 4. 处理边缘覆盖

取三个估算距离的最小值，最靠近任一边的位置都能进入轮廓。`smoothstep` 给边界留下平滑过渡。`Amount` 控制外侧门限，因此改变的是可见线宽。 [Scene.frag · L19–22](../assets/shaders/80_Barycentrics/Scene.frag#L19-L22)

### 5. 分开观察面与边

手工用权重混合三个颜色，再偏向第三个顶点，得到有切面感的底色。线框档只保留深色背景，RGB 档直接输出三个权重。最后统一叠加浅色轮廓。 [Scene.frag · L21–31](../assets/shaders/80_Barycentrics/Scene.frag#L21-L31)

## 动手验证

在左上角用 `Mode` 切换 `Porcelain`、`Wireframe`、`Barycentric RGB`。

在彩色玻璃、线框和重心坐标之间切换。Amount 控制像素线宽。

**对照实验**　冻结画面后选择 Barycentric RGB，沿一条边观察对应颜色分量逐渐消失。切换到 Wireframe 并增大 `Amount`，比较狭长三角形和宽三角形的边。在三角形中心，三个权重相近。

**排查方法**　若线宽随三角形大小明显改变，检查是否直接把权重当成像素距离。若三个顶点读到相同颜色，检查片元输入的 `pervertexEXT` 与数组声明，并核对顶点输出位置。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 80_Barycentrics
.\build\examples\Release\80_Barycentrics.exe
python tools/validate_examples.py --only 80 --exercise --frames 7 --capture
```

主要接口为 `VK_KHR_fragment_shader_barycentric`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 任务着色器与网格簇剔除](../79_MeshShading/README.md) · [下一例 · 可变片元着色率](../81_ShadingRate/README.md)
