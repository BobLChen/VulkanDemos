# 14 纹理数组与地形混合

[全部示例](../README.md) · [上一例](../13_DynamicUniformBuffer/README.md) · [下一例](../15_Texture3D/README.md)

用同一套描述符访问多层地表颜色和法线，观察材质沿山体的分布。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 14_TextureArray
.\build\examples\Release\14_TextureArray.exe
```

切换 Debug，并开启 AutoRotate。检查山顶、坡面与低地的材质过渡。

## 代码导读

在 [TextureArray.cpp](TextureArray.cpp) 中查看 `LoadAssets` 和 `UpdateUI`。将雪地、岩石、地表和熔岩等贴图分别放入数组图层。着色器依据地形属性选择图层并混合采样结果。

同一数组的各层应使用兼容的尺寸和格式。颜色数组与法线数组要保持相同的图层编号。

## 关联文件

- [着色器 14_TextureArray](../assets/shaders/14_TextureArray/)
- [obj.vert](../assets/shaders/14_TextureArray/obj.vert)、[obj.frag](../assets/shaders/14_TextureArray/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 14 --frames 12 --capture
```

检查 `build/validation/14_TextureArray.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）、`Debug`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 14 --exercise --frames 36 --logs build/validation/options
```
