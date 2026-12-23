# 15 三维颜色查找表

[全部示例](../README.md) · [上一例](../14_TextureArray/README.md) · [下一例](../16_OptimizeShaderAndLayout/README.md)

在四个区域中同时查看原图、调色结果和三维纹理的切片。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 15_Texture3D
.\build\examples\Release\15_Texture3D.exe
```

拖动 DebugLut 观察下方切片，随后对比上方原图和调色图中的高光与阴影。

## 代码导读

在 [Texture3D.cpp](Texture3D.cpp) 中查看 `LoadAssets` 和 `UpdateUI`。把颜色变换编码到三维纹理中，以输入颜色的三个分量为采样坐标。调试区域固定一个维度，显示另外两个维度上的颜色变化。

三维纹理第三维参与连续插值。采样时需考虑纹素中心并限制边缘寻址。

## 关联文件

- [共享的复古色调查找表](../common/SepiaLut.h)
- [着色器 15_Texture3D](../assets/shaders/15_Texture3D/)

## 单例验证

```powershell
python tools/validate_examples.py --only 15 --frames 12 --capture
```

检查 `build/validation/15_Texture3D.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
