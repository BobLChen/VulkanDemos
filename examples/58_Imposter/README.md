# 58 多视角替身纹理

[全部示例](../README.md) · [上一例](../57_GodRay/README.md) · [下一例](../59_MotionBlur/README.md)

用预先绘制的多视角图集近似三维模型，降低主场景的几何开销。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 58_Imposter
.\build\examples\Release\58_Imposter.exe
```

围绕南瓜改变观察方向，检查图集切换处的轮廓和光照，尤其留意朝向跨越首尾列时的连续性。

## 代码导读

在 [ImposterDemo.cpp](ImposterDemo.cpp) 中查看 `GenImposterAssets` 和 `Draw`。从水平和俯仰方向采样模型，把颜色与法线写入图集。运行时依据观察方向选择对应区域，在替身几何上恢复外观。

图集包含 16×16 个视角。纹理边缘的过滤可能引入相邻视角的颜色，需要区分视角间距和单格纹素间距。

## 关联文件

- [着色器 58_Imposter](../assets/shaders/58_Imposter/)
- [diffuse.vert](../assets/shaders/58_Imposter/diffuse.vert)、[imposter.vert](../assets/shaders/58_Imposter/imposter.vert)、[normal.vert](../assets/shaders/58_Imposter/normal.vert)、[diffuse.frag](../assets/shaders/58_Imposter/diffuse.frag)、[imposter.frag](../assets/shaders/58_Imposter/imposter.frag)、[normal.frag](../assets/shaders/58_Imposter/normal.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 58 --frames 12 --capture
```

检查 `build/validation/58_Imposter.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
