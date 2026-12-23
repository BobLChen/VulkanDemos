# 57 径向散射光束

[全部示例](../README.md) · [上一例](../56_PBR_IBL/README.md) · [下一例](../58_Imposter/README.md)

从发光轮廓与遮挡关系生成向外扩散的光束。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 57_GodRay
.\build\examples\Release\57_GodRay.exe
```

逐项改变 Density、Decay 和 Weight，观察南瓜眼睛周围光束的长度、亮度和衰减。

## 代码导读

在 [GodRayDemo.cpp](GodRayDemo.cpp) 中查看 `DrawLight` 和 `DrawFinal`。先绘制光源和遮挡纹理，再沿屏幕像素到光源投影位置的方向多次采样。每次采样按衰减参数累积并合成到场景。

光源的投影坐标要与离屏纹理纵轴约定一致。放大曝光前先检查遮挡结果。

## 关联文件

- [着色器 57_GodRay](../assets/shaders/57_GodRay/)
- [combine.vert](../assets/shaders/57_GodRay/combine.vert)、[emissive.vert](../assets/shaders/57_GodRay/emissive.vert)、[obj.vert](../assets/shaders/57_GodRay/obj.vert)、[combine.frag](../assets/shaders/57_GodRay/combine.frag)、[emissive.frag](../assets/shaders/57_GodRay/emissive.frag)、[obj.frag](../assets/shaders/57_GodRay/obj.frag)

目录还保留历史文件 `godray.vert.spv`，仓库中没有对应的 GLSL 源文件。当前示例不加载该文件，重编着色器时也不依赖它。

## 单例验证

```powershell
python tools/validate_examples.py --only 57 --frames 12 --capture
```

检查 `build/validation/57_GodRay.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
