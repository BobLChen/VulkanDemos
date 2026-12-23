# 34 基础阴影映射

[全部示例](../README.md) · [上一例](../33_InstanceDraw/README.md) · [下一例](../35_PCFShadow/README.md)

从光源位置生成深度纹理，在主相机绘制时判断表面是否被遮挡。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 34_SimpleShadow
.\build\examples\Release\34_SimpleShadow.exe
```

打开 Auto Spin，观察地面阴影与右上角深度预览的对应关系，留意物体和地面接触处。

## 代码导读

在 [SimpleShadowDemo.cpp](SimpleShadowDemo.cpp) 中查看 `UpdateLight` 和 `CreateRenderTarget`。第一遍只记录光源看到的最近深度。场景绘制时把世界坐标转换到光源的投影空间，比较接收点与纹理中的深度。

同一深度在写入和比较时要使用一致的投影与坐标映射。下一例展示边缘过滤。

## 关联文件

- [着色器 34_SimpleShadow](../assets/shaders/34_SimpleShadow/)
- [Debug.vert](../assets/shaders/34_SimpleShadow/Debug.vert)、[Depth.vert](../assets/shaders/34_SimpleShadow/Depth.vert)、[obj.vert](../assets/shaders/34_SimpleShadow/obj.vert)、[Debug.frag](../assets/shaders/34_SimpleShadow/Debug.frag)、[Depth.frag](../assets/shaders/34_SimpleShadow/Depth.frag)、[obj.frag](../assets/shaders/34_SimpleShadow/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 34 --frames 12 --capture
```

检查 `build/validation/34_SimpleShadow.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Auto Spin`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 34 --exercise --frames 36 --logs build/validation/options
```
