# 108 子组内统一控制流与活跃线程

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/108_SubgroupFlow/Main.comp)

对每个子组先执行投票，所有成员根据统一的票数决定是否进入分支，在汇合点后继续着色。非空时才读取第一个活跃线程。

## 运行与观察

第一档按票数着色，第二档仅保留活跃成员，第三档以黄色突出被选出的线程。

模式包括 `Majority`、`Active lanes`、`Leaders`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 108_SubgroupFlow
.\build\examples\Release\108_SubgroupFlow.exe
python tools/validate_examples.py --only 108 --exercise --capture
```

主要接口为 `VK_KHR_shader_subgroup_uniform_control_flow`。Android 版通过设备能力检查后可从目录启动。
