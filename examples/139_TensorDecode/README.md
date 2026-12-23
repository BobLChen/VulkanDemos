# 139 张量块解码与协作矩阵归约

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Multiply.comp](../assets/shaders/139_TensorDecode/Multiply.comp) · [Heat.comp](../assets/shaders/139_TensorDecode/Heat.comp)

在 115 号的基础上把 FP16 权重每两个打包为一个 32 位块，使用张量寻址和标量、向量解码回调加载。矩阵乘加之后还可在协作矩阵上直接按行归约，或者逐元素修改对角线。

## 运行与观察

第一种模式应还原图案，第二种按行显示总和，第三种加强对角线。每帧检查 256 个输出与 CPU 是否相同。

模式包括 `Decode pairs`、`Row reduction`、`Boost diagonal`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 139_TensorDecode
.\build\examples\Release\139_TensorDecode.exe
python tools/validate_examples.py --only 139 --exercise --capture
```

主要接口为 `NV_cooperative_matrix2 / decode vector`。此例使用桌面版 Vulkan SDK 构建。
