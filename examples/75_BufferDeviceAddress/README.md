# 75 按设备地址遍历 GPU 粒子链

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Trail.vert](../assets/shaders/75_BufferDeviceAddress/Trail.vert) · [Glow.frag](../assets/shaders/75_BufferDeviceAddress/Glow.frag)

把一条粒子链交错存放在两个独立 VkBuffer 中。顶点着色器从推送常量接收首节点的真实设备地址，通过 buffer_reference 在分配之间跳转，标量布局下节点占 24 字节。

## 运行与观察

改变 Amount 观察链上的粒子逐个显现。每个实例从头遍历到自己的节点，颜色渐变能帮助发现步长或链接次序错误。演示刻意采用短链，避免把线性查找用在大规模粒子系统。

模式包括 `Archipelago`、`Binary stars`、`Helix`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 75_BufferDeviceAddress
.\build\examples\Release\75_BufferDeviceAddress.exe
python tools/validate_examples.py --only 75 --exercise --capture
```

主要接口为 `bufferDeviceAddress / scalarBlockLayout`。Android 版通过设备能力检查后可从目录启动。
