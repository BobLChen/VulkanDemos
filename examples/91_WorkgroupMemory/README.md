# 91 工作组共享内存清零与子组归约

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Main.comp](../assets/shaders/91_WorkgroupMemory/Main.comp)

工作组内三个累加器使用空初始化器。每个子组先做归约，由一个选出的线程累加，再在工作组内同步。

![91_WorkgroupMemory · Windows · NVIDIA GeForce RTX 4080 · `Source`](../../preview/91_WorkgroupMemory.png)

Windows · NVIDIA GeForce RTX 4080 · `Source`

<details>
<summary>查看 Android 真机截图</summary>

![91_WorkgroupMemory · Android · Adreno 740 · Source](../../preview/91_WorkgroupMemory_Android.png)

Android · Adreno 740 · Source

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 91 --exercise --frames 7 --logs build/validation/91-frame7
```

</details>

## 工作原理

计算一个 8×8 小块的平均颜色时，可以先在子组内部求和，再让每个子组的一条通道写共享内存。这样每个子组只需对三个颜色通道各做一次原子加法。工作组同步完成后，全部 64 条调用能读到同一个总和。

**设备准备**　`shaderZeroInitializeWorkgroupMemory` 让着色器可以给工作组共享变量指定零初值。再找出读取汇总值之前的工作组屏障，区分初始化与同步各自解决的问题。

按执行顺序阅读　[应用版本](Demo.cpp#L9-L16) → [查询和启用特性](Demo.cpp#L19-L45) → [准备资源](Demo.cpp#L47-L84) → [录制命令](Demo.cpp#L86-L95)

## 实现步骤

### 1. 检查归约条件

要求工作组内存零初始化和子组大小控制，再检查算术操作支持位。计算阶段必须能请求选定宽度，且宽度不能大于本例 64 个调用的工作组。 [Demo.cpp · L57–84](Demo.cpp#L57-L84)

### 2. 用初始值建立累加器

三个 `shared uint` 分别存红、绿、蓝的和。空初始化器使每个工作组从零开始。变量在组内共享，不会跨工作组累加成整张图的总和。 [Main.comp · L16–18](../assets/shaders/91_WorkgroupMemory/Main.comp#L16-L18)

### 3. 先计算局部和

从半径和极角生成高频颜色，将每个分量乘 255 后转为无符号整数。`subgroupAdd` 给同一子组的参与调用返回一致的求和结果。 [Main.comp · L22–29](../assets/shaders/91_WorkgroupMemory/Main.comp#L22-L29)

### 4. 合并子组结果

`subgroupElect` 在每个子组中只选一个调用做三次原子加法。之后所有调用都要到达 `barrier()`。原子加法解决多个写入者的竞争，屏障保证读取时所有子组已经贡献完数据。 [Main.comp · L29–36](../assets/shaders/91_WorkgroupMemory/Main.comp#L29-L36)

```glsl
uvec3 sum = subgroupAdd(uvec3(src * 255.));
if (subgroupElect())
{
    atomicAdd(red, sum.x);
    atomicAdd(green, sum.y);
    atomicAdd(blue, sum.z);
}
barrier();
```

### 5. 按正确的分母恢复平均值

整块模式用共享总和除以 64 × 255。子组模式用各自的局部和除以实际子组大小乘 255。源图模式绕过平均值，便于定位细节损失。 [Main.comp · L37–44](../assets/shaders/91_WorkgroupMemory/Main.comp#L37-L44)

## 动手验证

在左上角用 `Mode` 切换 `Source`、`Tile average`、`Subgroup average`。

逐像素、8×8 块平均、子组平均呈现不同的细节。64 线程子组设备的后两档会一致。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `Source` | 64 threads / subgroup 32 | 64 threads / subgroup 64 |
| `Tile average` | 64 threads / subgroup 32 | 64 threads / subgroup 64 |
| `Subgroup average` | 64 threads / subgroup 32 | 64 threads / subgroup 64 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　暂停并逐步提高 `Amount`，使环带变密。比较两种平均值丢失细节的程度。若子组大小为 32，一个工作组只需两次选举、共六次原子加法。若宽度为 64，两种平均值应相同。

**排查方法**　结果过亮先检查是否每条通道都加了一遍子组和。边缘出现随机错误时确认越界调用没有在屏障之前提前退出。本例在最终写图像时才判断范围。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 91_WorkgroupMemory
.\build\examples\Release\91_WorkgroupMemory.exe
python tools/validate_examples.py --only 91 --exercise --frames 7 --capture
```

主要接口为 `zeroInitializeWorkgroupMemory / subgroup arithmetic`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 整数点积与四通道打包运算](../90_IntegerDot/README.md) · [下一例 · 片元降级与终止](../92_HelperInvocations/README.md)
