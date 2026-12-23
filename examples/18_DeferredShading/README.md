# 18 延迟着色与位置附件

[全部示例](../README.md) · [上一例](../17_InputAttachments/README.md) · [下一例](../19_OptimizeDeferredShading/README.md)

将小屋几何信息写入 G-buffer，再由全屏绘制计算多光源照明。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 18_DeferredShading
.\build\examples\Release\18_DeferredShading.exe
```

点击 Random 改变灯光分布，检查同一位置的墙面和屋顶是否呈现不同明暗。

## 代码导读

在 [DeferredShading.cpp](DeferredShading.cpp) 中查看 `CreateAttachments` 和 `CreateRenderPass`。几何子通道写入颜色、法线、位置和深度。光照子通道从输入附件取回属性，按灯光参数累加颜色。

位置附件便于检查空间计算，但需要额外的附件带宽。19 号用深度重建位置。

## 关联文件

- [着色器 18_DeferredShading](../assets/shaders/18_DeferredShading/)
- [obj.vert](../assets/shaders/18_DeferredShading/obj.vert)、[quad.vert](../assets/shaders/18_DeferredShading/quad.vert)、[obj.frag](../assets/shaders/18_DeferredShading/obj.frag)、[quad.frag](../assets/shaders/18_DeferredShading/quad.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 18 --frames 12 --capture
```

检查 `build/validation/18_DeferredShading.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
