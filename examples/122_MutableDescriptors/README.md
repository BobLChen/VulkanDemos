# 122 可变描述符、运行时常量数组与64位索引

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Uniform.comp](../assets/shaders/122_MutableDescriptors/Uniform.comp) · [Storage.comp](../assets/shaders/122_MutableDescriptors/Storage.comp)

把一个可变槽位限制为常量缓冲和存储缓冲两种类型。池为一个集合预留空间并允许超额分配，再实际申请两个集合。读取颜色时分别使用运行时长度常量数组和64位存储索引。

## 运行与观察

第一和第三档都用集合0，但槽位从常量缓冲改为存储缓冲。中间档使用集合1，颜色随绑定来源变化。

模式包括 `UBO`、`SSBO`、`Remap`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 122_MutableDescriptors
.\build\examples\Release\122_MutableDescriptors.exe
python tools/validate_examples.py --only 122 --exercise --capture
```

主要接口为 `Mutable descriptor type / 64-bit indexing`。此例使用桌面版 Vulkan SDK 构建。
