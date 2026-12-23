# 56 基于图像的环境光照

[全部示例](../README.md) · [上一例](../55_PBR_DirectLighting/README.md) · [下一例](../57_GodRay/README.md)

在 55 号的材质上加入环境漫反射与粗糙镜面反射。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 56_PBR_IBL
.\build\examples\Release\56_PBR_IBL.exe
```

从低到高调整 Roughness，观察鞋面反射是否由清晰变得模糊。固定参数后调整 Exposure 比较背景与主体。

## 代码导读

在 [PBRIBLDemo.cpp](PBRIBLDemo.cpp) 中查看 `GenEnvIrradiance` 和 `GenEnvPrefiltered`。从 HDR 立方体生成辐照度图和不同粗糙度的预过滤纹理，配合 BRDF 积分查找表计算环境贡献。

环境预计算在初始化阶段完成。镜面采样的细节层级要和预过滤时的粗糙度分布匹配。

## 关联文件

- [着色器 56_PBR_IBL](../assets/shaders/56_PBR_IBL/)

## 单例验证

```powershell
python tools/validate_examples.py --only 56 --frames 12 --capture
```

检查 `build/validation/56_PBR_IBL.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0 至 5）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 56 --exercise --frames 36 --logs build/validation/options
```
