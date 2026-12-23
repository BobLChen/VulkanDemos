# 55 直接光照下的物理材质

[全部示例](../README.md) · [上一例](../54_ThreadedRendering/README.md) · [下一例](../56_PBR_IBL/README.md)

用同一双鞋观察金属度、粗糙度和光照强度对高光的影响。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 55_PBR_DirectLighting
.\build\examples\Release\55_PBR_DirectLighting.exe
```

固定 LightColor，先调 Roughness 观察高光宽度，再调 Metallic 比较颜色。使用 Debug 检查材质通道。

## 代码导读

在 [PBRDirectLightingDemo.cpp](PBRDirectLightingDemo.cpp) 中查看 `LoadAssets` 和 `Draw`。读取基础颜色、法线和打包的遮蔽粗糙度金属度纹理。片元着色器根据视线、光线及表面法线计算漫反射和镜面项。

材质参数纹理应按数值读取。基础颜色、照明计算和最终显示要区分线性与显示空间。

## 关联文件

- [着色器 55_PBR_DirectLighting](../assets/shaders/55_PBR_DirectLighting/)
- [obj.vert](../assets/shaders/55_PBR_DirectLighting/obj.vert)、[obj.frag](../assets/shaders/55_PBR_DirectLighting/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 55 --frames 12 --capture
```

检查 `build/validation/55_PBR_DirectLighting.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0 至 5）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 55 --exercise --frames 36 --logs build/validation/options
```
