# 11 皮肤纹理和预积分光照

[全部示例](../README.md) · [上一例](../10_Pipelines/README.md) · [下一例](../12_PushConstants/README.md)

在头部模型上组合基础颜色、法线和预积分查找表。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 11_Texture
.\build\examples\Release\11_Texture.exe
```

转动 LightDirection，比较耳廓、鼻翼和脸颊的过渡。保持灯光不动，再调 Curvature 和 Exposure。

## 代码导读

在 [Texture.cpp](Texture.cpp) 中查看 `LoadAssets` 和 `UpdateUI`。片元阶段通过法线和光线方向查找光照响应。曲率与模糊级别改变明暗交界的颜色分布。

法线和查找表携带数值数据。调整颜色空间时要区分这些数据与用于显示的基础色。

## 关联文件

- [着色器 11_Texture](../assets/shaders/11_Texture/)
- [texture.vert](../assets/shaders/11_Texture/texture.vert)、[texture.frag](../assets/shaders/11_Texture/texture.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 11 --frames 12 --capture
```

检查 `build/validation/11_Texture.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
