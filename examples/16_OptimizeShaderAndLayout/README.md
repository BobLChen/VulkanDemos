# 16 着色器反射与管线布局

[全部示例](../README.md) · [上一例](../15_Texture3D/README.md) · [下一例](../17_InputAttachments/README.md)

沿用 15 号的四视图调色场景，比较自动生成布局后的资源绑定流程。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 16_OptimizeShaderAndLayout
.\build\examples\Release\16_OptimizeShaderAndLayout.exe
```

改变 DebugLut 并与 15 号在相同切片位置比较。四个视口的内容和相对位置应一致。

## 代码导读

在 [OptimizeShaderAndLayout.cpp](OptimizeShaderAndLayout.cpp) 中查看 `CreatePipelines` 和 `CreateDescriptorSet`。DVKShader 读取 SPIR-V 中的资源声明，生成描述符与管线布局。示例仍负责为每个绑定提供对应纹理或缓冲。

修改 GLSL 后要同步重建 SPIR-V。反射读取的是程序实际加载的二进制。

## 关联文件

- [共享的复古色调查找表](../common/SepiaLut.h)
- [着色器 16_OptimizeShaderAndLayout](../assets/shaders/16_OptimizeShaderAndLayout/)
- [着色器反射](../../Engine/Monkey/Demo/DVKShader.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 16 --frames 12 --capture
```

检查 `build/validation/16_OptimizeShaderAndLayout.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
