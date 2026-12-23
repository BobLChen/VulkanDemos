# 97 低位宽纹理与 HDR 块压缩

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Palette.frag](../assets/shaders/97_TextureFormats/Palette.frag)

查询 64 位格式标志，按真实位宽编码一张渐变图。桌面第三档使用 maintenance5 的 A1B5G5R5，手机第三档上传 ASTC HDR 的 4×4 常量色块，块内颜色为半精度。

## 运行与观察

对比面板的字节数和色阶。手机的 HDR 色阶覆盖不同曝光，降低 Amount 可以看到高亮细节。

模式包括 `RGBA8`、`RGBA4444`、`Third format`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 97_TextureFormats
.\build\examples\Release\97_TextureFormats.exe
python tools/validate_examples.py --only 97 --exercise --capture
```

主要接口为 `Format features 2 / A4R4G4B4 / ASTC HDR`。Android 版通过设备能力检查后可从目录启动。
