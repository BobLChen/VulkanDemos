# 61 CPU 光线追踪与纹理展示

[全部示例](../README.md) · [上一例](../60_DepthPeeling/README.md) · [下一例](../62_RTXRayTracingBasic/README.md)

在 CPU 上计算球体和地面的反射，再通过 Vulkan 上传和显示图像。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 61_CPURayTracing
.\build\examples\Release\61_CPURayTracing.exe
```

观察不同颜色球体与地面上的倒影。对照 44 号的计算着色器路径，区分求交位置和最终显示步骤。

## 代码导读

在 [CPURayTracingDemo.cpp](CPURayTracingDemo.cpp) 中查看 `CPURayTracing` 和 `SetupGfxCommand`。按像素构造相机射线，对球体求交并按漫反射或金属材质继续散射。[线程池](TaskThreadPool.cpp) 按扫描线分发任务，每个像素按实际采样数求平均。所有扫描线完成后，主线程将颜色数据上传为二维纹理。

本例启动时完成 CPU 计算，之后展示生成的纹理。界面呈现帧率不能代表 CPU 追踪吞吐量。

## 关联文件

- [着色器 61_CPURayTracing](../assets/shaders/61_CPURayTracing/)
- [Texture.vert](../assets/shaders/61_CPURayTracing/Texture.vert)、[Texture.frag](../assets/shaders/61_CPURayTracing/Texture.frag)
- [光线求交](RayTracing.cpp) · [材质](Material.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 61 --frames 12 --capture
```

检查 `build/validation/61_CPURayTracing.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
