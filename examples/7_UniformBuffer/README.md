# 7 片元着色器的数值参数

[全部示例](../README.md) · [上一例](../6_ImageGUI/README.md) · [下一例](../8_OptimizeVertexIndexBuffer/README.md)

用统一缓冲控制黑白渐变带，观察参数与像素结果的对应关系。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 7_UniformBuffer
.\build\examples\Release\7_UniformBuffer.exe
```

分别改变三个滑块。把 k 拖到零，再改变 cutoff 让边界相交，观察过渡区如何变化。

## 代码导读

在 [UniformBuffer.cpp](UniformBuffer.cpp) 中查看 `UpdateUI` 和 `UpdateUniformBuffers`。顶点阶段传递纹理坐标。片元阶段用 omega 计算左边界，用 k 和 cutoff 决定右边界，在两者之间进行余弦插值。

边界重合时改用阶跃。斜率的分母设有下限，避免零除向输出传播无效值。

## 关联文件

- [着色器 7_UniformBuffer](../assets/shaders/7_UniformBuffer/)
- [diffuse.vert](../assets/shaders/7_UniformBuffer/diffuse.vert)、[diffuse.frag](../assets/shaders/7_UniformBuffer/diffuse.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 7 --frames 12 --capture
```

检查 `build/validation/7_UniformBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
