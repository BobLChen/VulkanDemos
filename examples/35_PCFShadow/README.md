# 35 PCF 软阴影

[全部示例](../README.md) · [上一例](../34_SimpleShadow/README.md) · [下一例](../36_OmniShadow/README.md)

通过多次深度比较的平均值减轻阴影边缘锯齿。

![35 · PCF 软阴影 · Windows](../../preview/35_PCFShadow.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![35 · PCF 软阴影 · Android](../../preview/35_PCFShadow_Android.png)

</details>

## 工作原理

PCF（Percentage-Closer Filtering）在一组邻域位置分别判断是否受光，再平均这些判断。这样阴影边缘有部分位置被遮挡时，就能得到介于全亮和全暗之间的系数。对深度先取平均再比较，只会得到一次二值判断。

## 实现步骤

### 1. 分离两个变量

Shadow 选择单点比较或 PCF。Bias 修改比较用的深度，Step 修改空间采样距离。固定一个再调另一个，才能判断变化来自错误遮挡还是滤波范围。 [PCFShadowDemo.cpp · L153–173](PCFShadowDemo.cpp#L153-L173)

### 2. 建立单点基准

将当前投影深度减去偏移，与阴影贴图中心位置比较。此分支的直接光可见性只有 0 和 1，和 34 号为了演示保留一半亮度的做法有区别。 [SimpleShadow.frag · L31–37](../assets/shaders/35_PCFShadow/SimpleShadow.frag#L31-L37)

### 3. 将步长变成纹素距离

用 `textureSize` 取得深度图宽高并分别取倒数。这样横向和纵向的偏移都以阴影图纹素计量，不受主窗口分辨率影响。 [PCFShadow.frag · L59–61](../assets/shaders/35_PCFShadow/PCFShadow.frag#L59-L61)

### 4. 计算受光比例

将 25 个泊松盘偏移乘以纹素步长和 Step，每次比较后只加 0 或 1。循环结束除以 25 得到可见性。光照计算使用这个比例调节直接光。 [PCFShadow.frag · L63–70](../assets/shaders/35_PCFShadow/PCFShadow.frag#L63-L70)

```glsl
float shadow = 0.0;
for (int i = 0; i < 25; ++i)
{
    vec2 offset  = Poisson25[i] * texStep * shadowParam.bias.y;
    float depth1 = texture(shadowMap, inShadowCoord.xy + offset).r;
    shadow += depth0 >= depth1 ? 0.0 : 1.0;
}
shadow /= 25;
```

### 5. 对照渲染结果

两种滤镜共用同一遍光源深度绘制。回到相机视角后按面板选择绑定材质，观察脚底附近的接触阴影与远处斜向边缘。 [PCFShadowDemo.cpp · L321–414](PCFShadowDemo.cpp#L321-L414)

## 动手验证

从 Shadow 切换到 PCF，分别调 Bias 和 Step。比较接触处的自遮挡与远处边缘的平滑程度。

**对照实验**　假设 25 个采样点有 10 个受光，可见性就是 0.4。将 Step 调到 0 时所有采样落在同一点，结果应退化为单点比较。保持 Step 不变再逐渐增大 Bias。

**排查方法**　边界变软但接触处悬空时，先减小 Bias。只有边缘出现固定方向的重复图案时，再核对样本位置、纹理尺寸以及 Step 是否过大。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 35_PCFShadow
.\build\examples\Release\35_PCFShadow.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 35 --frames 12
```

## 关联文件

- [主程序](PCFShadowDemo.cpp)
- [着色器 35_PCFShadow](../assets/shaders/35_PCFShadow/)

## 单例验证

```powershell
python tools/validate_examples.py --only 35 --frames 12 --capture
```

检查 `build/validation/35_PCFShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Auto Spin`（0、1）、`Shadow`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 35 --exercise --frames 36 --logs build/validation/options
```
