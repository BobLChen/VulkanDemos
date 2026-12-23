# 69 分块前向光照

[全部示例](../README.md) · [上一例](../68_RTXPathTracing/README.md) · [下一例](../70_SDFFont/README.md)

在屏幕分块内筛选可见灯光，让片元阶段只遍历本块的灯光列表。

![69 · 分块前向光照 · Windows](../../preview/69_TileBasedForwardRendering.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![69 · 分块前向光照 · Android](../../preview/69_TileBasedForwardRendering_Android.png)

</details>

## 工作原理

场景有 512 盏灯，但一个像素通常只受附近少数灯影响。把屏幕分成 16×16 像素的小块，利用块内深度范围构造局部视锥。先由计算阶段筛灯，再让前向绘制只遍历本块列表，避免每个片元都检查全部光源。

## 实现步骤

### 1. 建立灯光和分块表

初始化每盏灯的位置、颜色与半径。横纵方向各自向上取整计算块数，末尾不满 16 像素也要分配记录。每块记录包含一个计数和最多 63 个灯光编号。 [TileBasedForwardRenderingDemo.cpp · L188–226](TileBasedForwardRenderingDemo.cpp#L188-L226)

### 2. 安排三个阶段

先画深度，再按块派发计算，最后进行带光照的正向绘制。预深度让计算阶段知道当前相机实际看见的范围，避免整段近远裁面都参与筛选。 [TileBasedForwardRenderingDemo.cpp · L484–494](TileBasedForwardRenderingDemo.cpp#L484-L494)

### 3. 求块内深度界限

由组内第一个调用扫描有效像素，跳过超出实际宽高的坐标。翻转 Y 后取得最小和最大深度，据此构造视锥并清空共享计数。屏障之后其他调用才能使用结果。 [lightCulling.comp · L133–157](../assets/shaders/69_TileBasedForwardRendering/lightCulling.comp#L133-L157)

### 4. 并行收集光源

组内 32 个调用按不同起点、相同步幅遍历灯光。球体与视锥相交时用原子加领取槽位，越过容量则不写。最终发布计数也限制到 63，密度过高的块会截断候选列表。 [lightCulling.comp · L159–177](../assets/shaders/69_TileBasedForwardRendering/lightCulling.comp#L159-L177)

```glsl
for (uint i = gl_LocalInvocationIndex; i < min(uint(uboLights.lightCount.x), uint(LIGHT_SIZE)); i += gl_WorkGroupSize.x)
{
    if (IsCollided(uboLights.lights[i], frustum))
    {
        uint slot = atomicAdd(lightCountForTile, 1);
        if (slot >= LIGHT_SIZE_PER_TILE)
        {
            break;
        }
        lightsCullingBuffer.lightVisiblities[tileIndex].lightIndices[slot] = i;
    }
}

barrier();

if (gl_LocalInvocationIndex == 0)
{
    lightsCullingBuffer.lightVisiblities[tileIndex].count = min(uint(LIGHT_SIZE_PER_TILE), lightCountForTile);
}
```

### 5. 保护跨阶段缓冲

计算前让上一轮片元读取结束，派发后把计算写入开放给片元读取。工作组内部的 `barrier` 只能协调组内执行，无法替代这里的管线屏障。 [TileBasedForwardRenderingDemo.cpp · L439–480](TileBasedForwardRenderingDemo.cpp#L439-L480)

### 6. 查找并使用列表

从片元坐标恢复块号，按行优先得到一维索引。Tile 模式显示计数与 63 的比值，Normal 模式显示编码法线。正常模式还要逐灯按片元实际距离排除球外点。 [obj.frag · L128–155](../assets/shaders/69_TileBasedForwardRendering/obj.frag#L128-L155)

## 动手验证

在 Debug 中切换 None、Normal 和 Tile。关注灯光覆盖密集处，以及最上方和最右侧不足整块的区域。

**对照实验**　宽度为 1400 时，水平方向应有 88 块。最后一块仅 8 列有效。若某块记录了 21 盏灯，Tile 模式灰度应接近三分之一。观察最右边缘是否也有合理的分块结果。

**排查方法**　光源区域上下镜像时，对照深度读取和片元寻址使用的 Y 翻转。局部亮度在灯光密集处突变时，先看 Tile 是否已接近全白，再查列表容量。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 69_TileBasedForwardRendering
.\build\examples\Release\69_TileBasedForwardRendering.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 69 --frames 12
```

## 关联文件

- [主程序](TileBasedForwardRenderingDemo.cpp)
- [着色器 69_TileBasedForwardRendering](../assets/shaders/69_TileBasedForwardRendering/)
- [lightCulling.comp](../assets/shaders/69_TileBasedForwardRendering/lightCulling.comp)、[depth.vert](../assets/shaders/69_TileBasedForwardRendering/depth.vert)、[obj.vert](../assets/shaders/69_TileBasedForwardRendering/obj.vert)、[depth.frag](../assets/shaders/69_TileBasedForwardRendering/depth.frag)、[obj.frag](../assets/shaders/69_TileBasedForwardRendering/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 69 --frames 12 --capture
```

检查 `build/validation/69_TileBasedForwardRendering.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Debug`（0、1、2）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 69 --exercise --frames 36 --logs build/validation/options
```
