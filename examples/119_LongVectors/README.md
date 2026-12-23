# 119 长向量、复制构造和融合乘加

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/119_LongVectors/Main.comp)

着色器使用八分量长向量保存谐波与权重，用显式融合乘加计算相位，将一个标量复制构造成颜色偏置。

## 运行与观察

在加权叠加、各通道权重和能量图之间切换，改变 Amount 可调节高频衰减。

模式包括 `Octaves`、`Weights`、`Energy`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 119_LongVectors
.\build\examples\Release\119_LongVectors.exe
python tools/validate_examples.py --only 119 --exercise --capture
```

主要接口为 `Long vectors / replicated composites / FMA`。此例使用桌面版 Vulkan SDK 构建。
