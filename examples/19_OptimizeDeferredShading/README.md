# 19 由深度重建位置

[全部示例](../README.md) · [上一例](../18_DeferredShading/README.md) · [下一例](../20_Material/README.md)

在延迟着色中省去独立位置附件，利用深度和相机参数恢复空间位置。

![19 · 由深度重建位置 · Windows](../../preview/19_OptimizeDeferredShading.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![19 · 由深度重建位置 · Android](../../preview/19_OptimizeDeferredShading_Android.png)

</details>

## 工作原理

第 18 例每个像素多存一份世界位置。这里利用屏幕位置已确定一条观察射线、深度确定射线上一点的性质，省去位置附件。代价是需要在照明阶段反解透视深度并变换坐标。

## 实现步骤

### 1. 精简附件

保留颜色、法线和深度。法线以零到一的区间存储，照明前再还原有符号分量。去掉原有的半精度四分量位置附件，单采样下每像素少一份 8 字节的存储。 [OptimizeDeferredShading.cpp · L142–188](OptimizeDeferredShading.cpp#L142-L188)

### 2. 构造远平面向量

用全屏顶点的横纵坐标乘远平面半宽、半高，Z 设为远裁距离。经光栅化插值后，每个片元得到视点指向对应远平面位置的向量。这里要保留长度。 [quad.vert · L24–31](../assets/shaders/19_OptimizeDeferredShading/quad.vert#L24-L31)

### 3. 反解非线性深度

令 `r = far / near`，由硬件深度 d 得到 `1 / ((1 - r) × d + r)`。该值是观察空间 Z 相对于远裁距离的比例，不能直接用 d 代替。 [quad.frag · L32–35](../assets/shaders/19_OptimizeDeferredShading/quad.frag#L32-L35)

```glsl
float Linear01Depth(float z)
{
    return 1.0 / (zBufferParams.x * z + zBufferParams.y);
}
```

### 4. 恢复世界坐标

乘远平面向量得到观察空间位置，补齐齐次分量 1 后乘逆观察矩阵。点要承受相机平移，因此这里使用 1。法线则从存储值乘二减一还原。 [quad.frag · L55–67](../assets/shaders/19_OptimizeDeferredShading/quad.frag#L55-L67)

```glsl
float zc0 = 1.0 - zFar / zNear;
float zc1 = zFar / zNear;
zBufferParams = vec4(zc0, zc1, zc0 / zFar, zc1 / zFar);

// world position
float depth   = subpassLoad(inputDepth).r;
float realZ01 = Linear01Depth(depth);
vec4 position = vec4(inRay.xyz * realZ01, 1.0);
position = paramData.invView * position;

// normal [0, 1] -> [-1, 1]
vec4 normal  = subpassLoad(inputNormal);
normal = normal * 2 - 1;
```

### 5. 对比中间结果

索引 0 执行灯光循环，其他分支依次输出底色、缩放后的位置、编码法线。位置分支除以 1500 便于显示，负分量仍可能在输出时被截掉。 [quad.frag · L72–105](../assets/shaders/19_OptimizeDeferredShading/quad.frag#L72-L105)

## 动手验证

拖动 Index 查看不同输出，再回到光照结果，点击 Random。对照 18 号确认小屋大小和光照位置合理。

**对照实验**　代入 d 为 0 和 1 两个端点，所得比例分别为 near / far 和 1。乘回远平面向量的 Z 后，正好落在近、远裁面。再转动视角看灯光是否贴着表面。

**排查方法**　画面中心正确而四角偏移，重点检查视场角、宽高比与远平面半宽高。整个位置图随相机平移时，再检查逆观察矩阵是否用的是本帧数据。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 19_OptimizeDeferredShading
.\build\examples\Release\19_OptimizeDeferredShading.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 19 --frames 12
```

## 关联文件

- [主程序](OptimizeDeferredShading.cpp)
- [着色器 19_OptimizeDeferredShading](../assets/shaders/19_OptimizeDeferredShading/)
- [obj.vert](../assets/shaders/19_OptimizeDeferredShading/obj.vert)、[quad.vert](../assets/shaders/19_OptimizeDeferredShading/quad.vert)、[obj.frag](../assets/shaders/19_OptimizeDeferredShading/obj.frag)、[quad.frag](../assets/shaders/19_OptimizeDeferredShading/quad.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 19 --frames 12 --capture
```

检查 `build/validation/19_OptimizeDeferredShading.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Index`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 19 --exercise --frames 36 --logs build/validation/options
```
