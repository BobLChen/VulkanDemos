# 92 片元降级与终止

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Scene.frag](../assets/shaders/92_HelperInvocations/Scene.frag)

在片元阶段分别使用降级为辅助调用与立即结束调用。导数计算安排在分支之前。两种模式使用互补掩码，便于对照覆盖范围。

![92_HelperInvocations · Windows · NVIDIA GeForce RTX 4080 · `Solid`](../../preview/92_HelperInvocations.png)

Windows · NVIDIA GeForce RTX 4080 · `Solid`

<details>
<summary>查看 Android 真机截图</summary>

![92_HelperInvocations · Android · Adreno 740 · Solid](../../preview/92_HelperInvocations_Android.png)

Android · Adreno 740 · Solid

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 92 --exercise --frames 7 --logs build/validation/92-frame7
```

</details>

## 工作原理

片元是否写颜色，与它是否继续执行着色器，是两个不同问题。降级后，调用以辅助身份继续参与后续计算，颜色写入不再生效。终止则直接结束当前调用。为了让结果清晰可见，本例给两种操作安排了相反的几何条件，还在分支前计算了用于抗锯齿的导数。

**设备准备**　将 `shaderDemoteToHelperInvocation` 和 `shaderTerminateInvocation` 分别对应到片元阶段的降级与终止路径。比较执行到分支之后，还有哪些调用会继续参与计算。

按执行顺序阅读　[应用版本](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L45) → [准备资源](Demo.cpp#L47-L58) → [录制命令](Demo.cpp#L60-L84)

## 实现步骤

### 1. 分别申请两种能力

在 Vulkan 1.3 功能结构上检查降级和终止两个开关。同一个片元模块包含两种操作，因此只打算看 Solid 也需要在创建管线时满足模块要求。 [Demo.cpp · L19–45](Demo.cpp#L19-L45)

### 2. 建立背景参照

用全屏三角形覆盖画布，每次开始渲染时先清屏。未写入的像素会露出清屏色。这使得最终画面可以显示哪些片元真正提交了颜色。 [Demo.cpp · L60–84](Demo.cpp#L60-L84)

### 3. 生成重复圆形

先按宽高比校正坐标，再用 `fract` 得到每格内的局部位置。`r` 是到格心的距离，`f` 是随位置和时间起伏的半径。两者的差决定轮廓位置。 [Scene.frag · L18–22](../assets/shaders/92_HelperInvocations/Scene.frag#L18-L22)

### 4. 在分支前计算导数

`fwidth(r)` 依赖邻近调用，先算好之后再执行条件。Demote 对圆外区域降级，Terminate 则结束圆内调用。边界相等时两个严格不等式都不会成立。 [Scene.frag · L23–31](../assets/shaders/92_HelperInvocations/Scene.frag#L23-L31)

```glsl
float width = max(fwidth(r), .004);
if (pc.mode == 1 && r > f)
{
    demote;
}
if (pc.mode == 2 && r < f)
{
    terminateInvocation;
}
```

### 5. 确认输出行为

剩余代码计算渐变和斜面高光。即使降级调用经过最终的颜色赋值，也不会写入颜色附件。仅看互补图案无法证明一条调用实际执行了多少条指令。 [Scene.frag · L32–33](../assets/shaders/92_HelperInvocations/Scene.frag#L32-L33)

## 动手验证

在左上角用 `Mode` 切换 `Solid`、`Demote`、`Terminate`。

Demote 保留圆内，Terminate 保留圆外。被移除的区域露出清屏色。

**对照实验**　暂停时间，固定网格密度，依次观察三档。先记住一个圆心和它旁边的间隙，确认后两档分别保留哪一处。再读第 20 和 21 行，区分掩码方向与指令语义。

**排查方法**　若边缘出现不稳定条纹，检查导数是否被挪到了不一致分支内。要单独比较覆盖结果，可在实验时给两条分支使用同一个判定条件，此时可见区域应相近。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 92_HelperInvocations
.\build\examples\Release\92_HelperInvocations.exe
python tools/validate_examples.py --only 92 --exercise --frames 7 --capture
```

主要接口为 `shaderDemoteToHelperInvocation / shaderTerminateInvocation`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 工作组共享内存清零与子组归约](../91_WorkgroupMemory/README.md) · [下一例 · 八位索引、实例分频与线段光栅化](../93_IndexedLines/README.md)
