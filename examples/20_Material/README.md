# 20 用材质管理延迟着色

[全部示例](../README.md) · [上一例](../19_OptimizeDeferredShading/README.md) · [下一例](../21_Stencil/README.md)

在 19 号的渲染流程中使用 DVKMaterial 管理两条子通道管线。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 20_Material
.\build\examples\Release\20_Material.exe
```

切换 Index，观察中间附件和最终光照。与 19 号对照描述符绑定和每个对象参数的提交位置。

## 代码导读

在 [MaterialDemo.cpp](MaterialDemo.cpp) 中查看 `Draw` 和 `UpdateUniform`。几何材质逐对象更新变换，光照材质绑定输入附件和灯光参数。每帧在记录绘制前完成材质数据更新。

材质的子通道索引、颜色输出数和输入附件必须和创建它的渲染通道相符。

## 关联文件

- [着色器 20_Material](../assets/shaders/20_Material/)
- [obj.vert](../assets/shaders/20_Material/obj.vert)、[quad.vert](../assets/shaders/20_Material/quad.vert)、[obj.frag](../assets/shaders/20_Material/obj.frag)、[quad.frag](../assets/shaders/20_Material/quad.frag)
- [材质实现](../../Engine/Monkey/Demo/DVKMaterial.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 20 --frames 12 --capture
```

检查 `build/validation/20_Material.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Index`（0 至 3）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 20 --exercise --frames 36 --logs build/validation/options
```
