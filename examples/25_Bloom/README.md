# 25 亮区提取和泛光

[全部示例](../README.md) · [上一例](../24_EdgeDetect/README.md) · [下一例](../26_SkeletonMatrix4x4/README.md)

将高亮区域缩小并模糊，再与原始场景合成。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 25_Bloom
.\build\examples\Release\25_Bloom.exe
```

分别改变 Bright 与 BlurStep，观察亮部范围和扩散半径。检查暗部边缘是否被过度提亮。

## 代码导读

在 [BloomDemo.cpp](BloomDemo.cpp) 中查看 `CreateRenderTarget` 和 `Draw`。先绘制铁匠场景，提取高亮，再交替使用两个低分辨率目标完成相邻方向的模糊，最后合成到屏幕。

重新写入先前采样过的目标时，布局转换也要等待前一次片元读取结束。

## 关联文件

- [着色器 25_Bloom](../assets/shaders/25_Bloom/)

## 单例验证

```powershell
python tools/validate_examples.py --only 25 --frames 12 --capture
```

检查 `build/validation/25_Bloom.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
