# 138 协作向量矩阵乘法

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Weights.comp](../assets/shaders/138_CooperativeVector/Weights.comp) · [Main.comp](../assets/shaders/138_CooperativeVector/Main.comp)

查询 GPU 支持的协作向量类型，使用 FP16 行主序权重矩阵变换 16 维输入。所有线程执行相同计算，由第一个线程把结果转换成 32 位浮点数写出。

## 运行与观察

柱图从左到右显示输出。单位矩阵保留顺序，反对角矩阵翻转顺序，三点核求相邻元素之和。逐项与 CPU 参考值比较。

模式包括 `Identity`、`Reverse`、`Box filter`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 138_CooperativeVector
.\build\examples\Release\138_CooperativeVector.exe
python tools/validate_examples.py --only 138 --exercise --capture
```

主要接口为 `NV_cooperative_vector / FP16`。此例使用桌面版 Vulkan SDK 构建。
