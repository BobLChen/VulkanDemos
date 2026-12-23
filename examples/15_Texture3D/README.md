# 15 三维颜色查找表

[全部示例](../README.md) · [上一例](../14_TextureArray/README.md) · [下一例](../16_OptimizeShaderAndLayout/README.md)

在四个区域中同时查看原图、调色结果和三维纹理的切片。

![15 · 三维颜色查找表 · Windows](../../preview/15_Texture3D.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![15 · 三维颜色查找表 · Android](../../preview/15_Texture3D_Android.png)

</details>

## 工作原理

三维查找表把一个 RGB 三元组映射到另一个 RGB 三元组。红、绿、蓝分别选取体纹理的三个坐标。图像本身依旧是二维的，第三维用来索引颜色空间，切片视图能帮助理解这个区别。

## 实现步骤

### 1. 建立体素网格

每个轴有 256 个离散值。顺序遍历蓝、绿、红三个维度，红色变化最快。每个体素保存 4 字节，原始数据共 64 MB。 [SepiaLut.h · L11–24](../common/SepiaLut.h#L11-L24)

### 2. 计算暖色映射

用输入的三分量分别做三次带权求和，对结果取整并限制到字节范围。最后写入不透明的 Alpha。三个系数组决定暖色的强弱。 [SepiaLut.h · L25–32](../common/SepiaLut.h#L25-L32)

```cpp
for (int32 x = 0; x < size; ++x)
{
    const float r = static_cast<float>(x);
    pixels[offset++] = channel(0.393f * r + 0.769f * g + 0.189f * b);
    pixels[offset++] = channel(0.349f * r + 0.686f * g + 0.168f * b);
    pixels[offset++] = channel(0.272f * r + 0.534f * g + 0.131f * b);
    pixels[offset++] = 255;
}
```

### 3. 上传两种维度的图像

原图使用二维纹理，颜色表由公共函数建立为三维纹理。两者绑定到调色管线，采样器在查表时处理相邻颜色格子的插值。 [Texture3D.cpp · L146–166](Texture3D.cpp#L146-L166)

### 4. 用颜色当坐标

第一次以 UV 取到原图像素，第二次直接以其 RGB 访问查找表。来自不同屏幕位置的同色像素会得到相同结果。 [lut.frag · L17–21](../assets/shaders/15_Texture3D/lut.frag#L17-L21)

```glsl
void main()
{
    vec4 color = texture(diffuseMap, inUV0);
    outFragColor = texture(lutMap, color.xyz);
}
```

### 5. 拆开四个视口

左上显示原图，右上显示查表结果。左下用原图的蓝通道作为查表深度，右下用滑块给出的固定深度。下方两格的红绿坐标都来自屏幕 UV。 [Texture3D.cpp · L222–275](Texture3D.cpp#L222-L275)

## 动手验证

观察右上图的暖色调。拖动 DebugLut 时，右下的固定蓝色切片会变化，左下的深度由原图决定，应保持不动。

**对照实验**　纯红输入对应体素 (255, 0, 0)。按表内系数取整后约为 (100, 89, 69)。把这个值和纯蓝输入的结果比较，可判断 X、Z 两轴有没有对调。

**排查方法**　图像颜色看似正常但切片不对时，区分原图 UV、原图蓝通道和固定切片三个来源。生成表时若最内层不是红色，采样坐标也要相应更换。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 15_Texture3D
.\build\examples\Release\15_Texture3D.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 15 --frames 12
```

## 关联文件

- [主程序](Texture3D.cpp)
- [共享的复古色调查找表](../common/SepiaLut.h)
- [着色器 15_Texture3D](../assets/shaders/15_Texture3D/)

## 单例验证

```powershell
python tools/validate_examples.py --only 15 --frames 12 --capture
```

检查 `build/validation/15_Texture3D.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
