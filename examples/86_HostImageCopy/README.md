# 86 主机与最优平铺图像直接拷贝

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Host.frag](../assets/shaders/86_HostImageCopy/Host.frag)

通过主机指针直接上传到最优平铺图像，用相反方向的拷贝读回并逐字节比较。通过格式特性 2 查询主机传输能力，用 mapMemory2 写入颜色系数。

## 运行与观察

查看上传图案及万花筒效果，Exact round trip 表示全部像素一致。面板还显示主机原样拷贝所需字节数。

模式包括 `Atlas`、`Kaleidoscope`、`Magnify`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 86_HostImageCopy
.\build\examples\Release\86_HostImageCopy.exe
python tools/validate_examples.py --only 86 --exercise --capture
```

主要接口为 `Vulkan 1.4 / hostImageCopy + mapMemory2`。此例使用桌面版 Vulkan SDK 构建。
