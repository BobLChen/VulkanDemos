# 71 子组与硬件执行单元可视化

[全部示例](../README.md) · [上一例](../70_SDFFont/README.md) · [下一例](../72_MeshLOD/README.md)

把片元执行时的子组调用号、Warp 和 SM 编号映射到屏幕颜色。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 71_ShuffleIntrinsics
.\build\examples\Release\71_ShuffleIntrinsics.exe
```

在 Type 中切换 SubGroupInvocation、WarpID、SMID 和 FirstInvocation。观察灰度图案与黄色标记的位置。

## 代码导读

在 [ShuffleIntrinsicsDemo.cpp](ShuffleIntrinsicsDemo.cpp) 中查看 `UpdateUI` 和 `Draw`。绘制覆盖屏幕的图元，在片元阶段读取当前调用和硬件单元编号。FirstInvocation 使用组内广播结果标出首个活动调用。

图案依赖 GPU 的实际调度和硬件数量。需要示例申请的 NVIDIA SM 内建变量与子组相关扩展。

设备扩展见源码中的 `VK_EXT_SHADER_SUBGROUP_BALLOT_EXTENSION_NAME`、`VK_EXT_SHADER_SUBGROUP_VOTE_EXTENSION_NAME`、`VK_NV_SHADER_SM_BUILTINS_EXTENSION_NAME`。

## 关联文件

- [着色器 71_ShuffleIntrinsics](../assets/shaders/71_ShuffleIntrinsics/)
- [shuffle.vert](../assets/shaders/71_ShuffleIntrinsics/shuffle.vert)、[shuffle.frag](../assets/shaders/71_ShuffleIntrinsics/shuffle.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 71 --frames 12 --capture
```

检查 `build/validation/71_ShuffleIntrinsics.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Type`（0 至 4）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 71 --exercise --frames 36 --logs build/validation/options
```
