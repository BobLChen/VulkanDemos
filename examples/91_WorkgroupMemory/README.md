# 91 工作组共享内存清零与子组归约

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/91_WorkgroupMemory/Main.comp)

工作组内三个累加器使用空初始化器。每个子组先做归约，由一个选出的线程累加，再在工作组内同步。

## 运行与观察

逐像素、8×8 块平均、子组平均呈现不同的细节。64 线程子组设备的后两档会一致。

模式包括 `Source`、`Tile average`、`Subgroup average`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 91_WorkgroupMemory
.\build\examples\Release\91_WorkgroupMemory.exe
python tools/validate_examples.py --only 91 --exercise --capture
```

主要接口为 `zeroInitializeWorkgroupMemory / subgroup arithmetic`。Android 版通过设备能力检查后可从目录启动。
