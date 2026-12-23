# 152 从 Vulkan 调度 PTX 内核

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Values.frag](../assets/shaders/152_CudaLaunch/Values.frag)

此目标单独启用 SDK 的试行扩展声明。Vulkan 命令缓冲直接调度内嵌的 256 线程 PTX 内核。若驱动返回 CUDA ELF 缓存，第三种模式还将其导入 NVX 接口，否则继续用 PTX。缓存只在当前设备的进程内使用。

## 运行与观察

切换线性、置换和缓存模式。面板标明实际走的接口与缓存字节数，逐项核对 256 个结果。

模式包括 `Ramp`、`Permutation`、`Cache import`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 152_CudaLaunch
.\build\examples\Release\152_CudaLaunch.exe
python tools/validate_examples.py --only 152 --exercise --capture
```

主要接口为 `NV_cuda_kernel_launch / NVX_binary_import`。此例使用桌面版 Vulkan SDK 构建。
