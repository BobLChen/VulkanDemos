# 72 网格简化与细节层级

[全部示例](../README.md) · [上一例](../71_ShuffleIntrinsics/README.md)

为同一个猴头模型准备多组索引，比较三角形预算与轮廓保真度。

![72 · 网格简化与细节层级 · Windows](../../preview/72_MeshLOD.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![72 · 网格简化与细节层级 · Android](../../preview/72_MeshLOD_Android.png)

</details>

## 工作原理

细节层级（LOD）用多组不同长度的索引描述同一份顶点。远处只需保留大轮廓，近处才需要鼻尖、耳廓和眼窝的细节。本例预先生成 15 级，手动选择索引区间，以便观察三角形预算与轮廓误差的关系。

## 实现步骤

### 1. 合并图元

每个顶点由位置和法线共 6 个 float 组成。把已写入的浮点数除以步幅，得到下一个图元的顶点基址，再给它的局部索引加上该值。这样能把多个图元接成完整网格。 [MeshLodDemo.cpp · L131–159](MeshLodDemo.cpp#L131-L159)

### 2. 整理基础网格

建立重复顶点重映射，同时更新索引和顶点数组。随后依次优化顶点缓存利用、重复覆盖与顶点读取顺序。先完成这些重排，后续各级就能共享同一份顶点。 [MeshLodDemo.cpp · L161–216](MeshLodDemo.cpp#L161-L216)

### 3. 分配三角形预算

第 0 级保留完整索引。从第 1 级开始，各级都按原始三角形数乘 `(15 - 级别) / 15` 得到目标，再乘 3 转成索引数。每次都从基础网格生成，避免逐级叠加误差。 [MeshLodDemo.cpp · L219–235](MeshLodDemo.cpp#L219-L235)

### 4. 寻找简化网格的精度

`meshopt_simplifySloppy` 尝试不同的空间网格大小，对顶点分组，再估计分组后仍然有效的三角形数。目标是让实际输出接近预算，不能假设一定恰好等于预算。 [simplifier.cpp · L1341–1363](simplifier.cpp#L1341-L1363)

### 5. 保存实际区间

如果本级没生成有效索引，就复用上一级。否则记下当前索引数组末尾和真实返回数量，再把有效部分追加到公共索引数组。相邻等级有时会得到同样的数量。 [MeshLodDemo.cpp · L236–244](MeshLodDemo.cpp#L236-L244)

```cpp
    if (realCount == 0)
    {
        m_LodGroups[lodIdx] = m_LodGroups[lodIdx - 1];
        continue;
    }
    m_LodGroups[lodIdx].start = demo::CheckedUint32(indices.size());
    m_LodGroups[lodIdx].count = demo::CheckedUint32(realCount);
    indices.insert(indices.end(), lodIndices.begin(), lodIndices.begin() + realCount);
}
```

### 6. 绘制指定的一段

根据滑块选择起始索引和索引数，交给 `vkCmdDrawIndexed`。面板中的 Tri 是当前实际索引数除以 3。切换时无需重载模型，也没有在运行时重新做简化。 [MeshLodDemo.cpp · L353–358](MeshLodDemo.cpp#L353-L358)

## 动手验证

将 LOD 从 0 拖到 14，观察耳朵、眼窝和鼻子的轮廓，结合面板中的几何统计比较各级。

**对照实验**　假设基础模型有 1500 个三角形，第 5 级预算是 1000 个，第 14 级是 100 个。沿固定视角从 0 拖到 14，记录最先丢失的轮廓，以及面板实际值和理论预算的差别。

**排查方法**　某一级偶尔画出破碎长三角形时，检查顶点基址与索引区间是否混用了字节数。相邻级别看起来相同时，先确认实际返回数量以及是否触发了上一层回退。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 72_MeshLOD
.\build\examples\Release\72_MeshLOD.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 72 --frames 12
```

## 关联文件

- [主程序](MeshLodDemo.cpp)
- [早期版本的操作动画](../../preview/72_MeshLOD.gif)
- [着色器 72_MeshLOD](../assets/shaders/72_MeshLOD/)
- [obj.vert](../assets/shaders/72_MeshLOD/obj.vert)、[obj.frag](../assets/shaders/72_MeshLOD/obj.frag)
- [网格简化](simplifier.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 72 --frames 12 --capture
```

检查 `build/validation/72_MeshLOD.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `LOD`（0 至 14）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 72 --exercise --frames 36 --logs build/validation/options
```
