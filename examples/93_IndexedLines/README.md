# 93 八位索引、实例分频与线段光栅化

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Orbit.vert](../assets/shaders/93_IndexedLines/Orbit.vert) · [Orbit.frag](../assets/shaders/93_IndexedLines/Orbit.frag)

用 129 字节的索引缓冲区画 128 条闭合曲线。颜色属性每四个实例更新一次，也可用零分频让所有实例共享第一个元素。桌面使用 maintenance5 指定有效索引区间。

## 运行与观察

比较 Bresenham 和矩形规则在曲线边缘的像素覆盖。Shared tint 中所有颜色一致。

模式包括 `Bresenham`、`Rectangle`、`Shared tint`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 93_IndexedLines
.\build\examples\Release\93_IndexedLines.exe
python tools/validate_examples.py --only 93 --exercise --capture
```

主要接口为 `Line rasterization / divisor / indexTypeUint8`。Android 版通过设备能力检查后可从目录启动。
