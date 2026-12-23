# 115 子组协作矩阵乘加与逐元素校验

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Multiply.comp](../assets/shaders/115_CooperativeMatrix/Multiply.comp) · [Heat.comp](../assets/shaders/115_CooperativeMatrix/Heat.comp)

查询支持的协作矩阵乘加形状，使用32线程子组执行16×16矩阵相乘。输入是可精确编码的半精度零和一，累加为单精度，CPU 独立检查全部256项。

## 运行与观察

从单位阵切换到上下镜像与三行卷积，观察热力图和匹配计数，所有模式都应为256。

模式包括 `Identity`、`Mirror`、`Convolution`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 115_CooperativeMatrix
.\build\examples\Release\115_CooperativeMatrix.exe
python tools/validate_examples.py --only 115 --exercise --capture
```

主要接口为 `VK_KHR_cooperative_matrix / FP16 x FP16 to FP32`。此例使用桌面版 Vulkan SDK 构建。
