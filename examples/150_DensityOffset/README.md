# 150 移动片段密度图的高精度区域

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Rate.frag](../assets/shaders/150_DensityOffset/Rate.frag) · [Display.frag](../assets/shaders/150_DensityOffset/Display.frag) · [Reference.frag](../assets/shaders/150_DensityOffset/Reference.frag)

Android 在绘制前上传一张放大的 R8G8 密度图，用子采样颜色附件接收画面。在 vkCmdEndRenderPass2 的扩展结构里传入按设备粒度对齐的偏移。片段着色器从 gl_FragSizeEXT 读取实际覆盖范围。

## 运行与观察

比较居中、负偏移和正偏移。绿色表示细粒度区域，蓝色与橙色分别表示更粗的覆盖区域。实际片元尺寸由设备选择，色带数量和位置会随设备变化。在 Adreno 740 上，居中时画面主要为绿色。负偏移和正偏移分别使右侧和左侧出现粗粒度区域。桌面版只展示预期的密度分区，面板明确标为 Reference。

模式包括 `Center`、`Negative X`、`Positive X`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 150_DensityOffset
.\build\examples\Release\150_DensityOffset.exe
python tools/validate_examples.py --only 150 --exercise --capture
```

主要接口为 `QCOM_fragment_density_map_offset`。Android 版通过设备能力检查后可从目录启动。
