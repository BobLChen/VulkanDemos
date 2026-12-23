# 98 双平面 4:4:4 色彩转换

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Chroma.frag](../assets/shaders/98_PlanarColor/Chroma.frag)

创建双平面的 4:4:4 图像，两个平面均为全分辨率。分别上传亮度和交错的两路色度，并绑定使用不同标准的不可变转换采样器。创建图像前先查询内存需求。

## 运行与观察

暂停后切换三种转换标准，比较棋盘上尤其是绿色区域的变化。

模式包括 `BT.601`、`BT.709`、`BT.2020`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 98_PlanarColor
.\build\examples\Release\98_PlanarColor.exe
python tools/validate_examples.py --only 98 --exercise --capture
```

主要接口为 `Y′CbCr 4:4:4 / maintenance4`。此例使用桌面版 Vulkan SDK 构建。
