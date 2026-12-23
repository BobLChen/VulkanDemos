# 14 纹理数组与地形混合

[全部示例](../README.md) · [上一例](../13_DynamicUniformBuffer/README.md) · [下一例](../15_Texture3D/README.md)

用同一套描述符访问多层地表颜色和法线，观察材质沿山体的分布。

![14 · 纹理数组与地形混合 · Windows](../../preview/14_TextureArray.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![14 · 纹理数组与地形混合 · Android](../../preview/14_TextureArray_Android.png)

</details>

## 工作原理

一张二维数组纹理容纳十二层图像。前四层是地表颜色，中间四层是对应法线，最后四层是调试色。地形每个顶点只需记住两种相邻材质的层号和权重，片元阶段便可复用同一套采样逻辑。

## 实现步骤

### 1. 给顶点留四个分量

在顶点记录末尾排列第一层编号、权重、第二层编号、权重。读取高度后确定雪线、地表线和岩石线，并为它们设置过渡带。 [TextureArray.cpp · L176–187](TextureArray.cpp#L176-L187)

### 2. 按海拔混合

高处分配雪和地表，中间分配岩石和地表，低处分配岩石和熔岩。用高度差除以带宽算出一个权重，另一个等于一减它，让总和始终为一。 [TextureArray.cpp · L189–216](TextureArray.cpp#L189-L216)

### 3. 固定数组顺序

按颜色、法线、调试色三组各四张上传。组内顺序要一致，这样颜色层 2 的法线就是层 6，对应调试色就是层 10。 [TextureArray.cpp · L234–252](TextureArray.cpp#L234-L252)

### 4. 还原法线

将两个索引各加一组步幅，按权重采样并相加。先从贴图值还原出有符号向量，再单位化并变换到光照空间。 [obj.frag · L24–30](../assets/shaders/14_TextureArray/obj.frag#L24-L30)

```glsl
mat3 TBN = mat3(inTangent, inBiTangent, inNormal);

vec4 normal0 = texture(diffuseMap, vec3(inUV0, inCustom.x + params.step * 1)) * inCustom.y;
vec4 normal1 = texture(diffuseMap, vec3(inUV0, inCustom.z + params.step * 1)) * inCustom.w;
vec3 normal  = normal0.xyz + normal1.xyz;
normal = normalize(2.0 * normal - vec3(1.0, 1.0, 1.0));
normal = TBN * normal;
```

### 5. 分离材质和光照检查

正常模式用原始层号混合颜色，Debug 模式改读相隔两组的纯色纹理。两种结果使用相同的法线光照，方便区分分层错误和纹理细节。 [obj.frag · L34–49](../assets/shaders/14_TextureArray/obj.frag#L34-L49)

## 动手验证

切换 Debug，并开启 AutoRotate。检查山顶、坡面与低地的材质过渡。

**对照实验**　在过渡带中点检查两个权重，各自应约为 0.5。切到 Debug，沿山坡找出两个纯色之间的混合区，再切回材质确认位置对应。

**排查方法**　地表颜色合理而受光方向突变时，先查法线组的层次顺序和偏移。雪线有跳变时再查顶点步幅、带宽以及过渡两端的权重。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 14_TextureArray
.\build\examples\Release\14_TextureArray.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 14 --frames 12
```

## 关联文件

- [主程序](TextureArray.cpp)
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
