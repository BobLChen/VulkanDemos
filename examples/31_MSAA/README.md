# 31 多重采样抗锯齿

[全部示例](../README.md) · [上一例](../30_SkinInstance/README.md) · [下一例](../32_FXAA/README.md)

观察多重采样如何改变密集线条的覆盖率。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 31_MSAA
.\build\examples\Release\31_MSAA.exe
```

反复切换 MSAA，比较球体两极和轮廓处的断线与阶梯。

## 代码导读

在 [MSAADemo.cpp](MSAADemo.cpp) 中查看 `CreateMSAARenderPass` 和 `GenerateLineSphere`。生成由大量经线构成的球体。启用 MSAA 时使用多样本颜色与深度附件，并将颜色解析到用于呈现的单样本图像。

样本数要同时符合颜色和深度格式的支持范围。切换时管线、渲染通道、帧缓冲和界面也要同步更新。

## 关联文件

- [着色器 31_MSAA](../assets/shaders/31_MSAA/)
- [obj.vert](../assets/shaders/31_MSAA/obj.vert)、[obj.frag](../assets/shaders/31_MSAA/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 31 --frames 12 --capture
```

检查 `build/validation/31_MSAA.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `MSAA`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 31 --exercise --frames 36 --logs build/validation/options
```
