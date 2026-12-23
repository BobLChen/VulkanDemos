# 76 可变长度描述符数组与非一致索引

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Swatches.frag](../assets/shaders/76_BindlessMaterials/Swatches.frag)

一次绘制使用一组运行期长度的采样器。布局声明 32 项，实际分配 12 项，只写入前 8 项。片元经 nonuniformEXT 选择不同纹理，录制后且提交前更新槽位 0。

## 运行与观察

将 Amount 从左拖至右，观察使用第 0 个槽位的球如何更换条纹。Weave 模式把不同纹理的选择细化到同一个球的局部。

模式包括 `Studio`、`Glazed ceramic`、`Weave`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 76_BindlessMaterials
.\build\examples\Release\76_BindlessMaterials.exe
python tools/validate_examples.py --only 76 --exercise --capture
```

主要接口为 `descriptorIndexing / nonuniformEXT`。Android 版通过设备能力检查后可从目录启动。
