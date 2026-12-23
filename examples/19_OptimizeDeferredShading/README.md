# 19 由深度重建位置

[全部示例](../README.md) · [上一例](../18_DeferredShading/README.md) · [下一例](../20_Material/README.md)

在延迟着色中省去独立位置附件，利用深度和相机参数恢复空间位置。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 19_OptimizeDeferredShading
.\build\examples\Release\19_OptimizeDeferredShading.exe
```

拖动 Index 查看不同输出，再回到光照结果，点击 Random。对照 18 号确认小屋大小和光照位置合理。

## 代码导读

在 [OptimizeDeferredShading.cpp](OptimizeDeferredShading.cpp) 中查看 `CreateAttachments` 和 `UpdateUniform`。将深度线性化，结合远平面上的视线方向恢复观察空间坐标，再用逆观察矩阵转到世界空间参与照明。

投影矩阵和远平面宽高必须取自同一视场角。只改其中一处会让光照随相机视角发生偏移。

## 关联文件

- [着色器 19_OptimizeDeferredShading](../assets/shaders/19_OptimizeDeferredShading/)
- [obj.vert](../assets/shaders/19_OptimizeDeferredShading/obj.vert)、[quad.vert](../assets/shaders/19_OptimizeDeferredShading/quad.vert)、[obj.frag](../assets/shaders/19_OptimizeDeferredShading/obj.frag)、[quad.frag](../assets/shaders/19_OptimizeDeferredShading/quad.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 19 --frames 12 --capture
```

检查 `build/validation/19_OptimizeDeferredShading.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Index`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 19 --exercise --frames 36 --logs build/validation/options
```
