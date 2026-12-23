# 51 鼠标射线拾取

[全部示例](../README.md) · [上一例](../50_PNTessellation/README.md) · [下一例](../52_HDRPipeline/README.md)

把屏幕指针转换成世界空间射线，找出它与场景三角形的交点。

![51 · 鼠标射线拾取 · Windows](../../preview/51_Pick.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![51 · 鼠标射线拾取 · Android](../../preview/51_Pick_Android.png)

</details>

## 工作原理

屏幕上的一个像素对应穿过场景的一条射线。拾取要解决两件事，先把指针变回世界空间方向，再从可能命中的多个三角形中选出最近的正向交点。画出被选中的三条边，能直接检查射线与渲染相机是否一致。

## 实现步骤

### 1. 将指针反投影

把窗口坐标缩放到负一到一并翻转 Y。应用逆投影恢复观察方向，再用逆观察矩阵的方向变换转到世界空间。相机位置单独作为原点，方向单位化。 [PickDemo.cpp · L165–187](PickDemo.cpp#L165-L187)

### 2. 使网格和射线同空间

逐个遍历网格和索引三元组。按顶点步幅读取位置，用网格关联节点的全局矩阵变换三个端点。这样有独立局部变换的部件也能使用同一条世界射线。 [PickDemo.cpp · L193–226](PickDemo.cpp#L193-L226)

### 3. 检查三角形内部

用两条边与射线做叉乘和点积。先用行列式排除近乎平行的射线，再检查重心参数 u、v 非负且两者之和不超过 1。返回的 t 表示沿射线的距离参数。 [PickDemo.cpp · L116–162](PickDemo.cpp#L116-L162)

### 4. 保留最近交点

要求 t 大于零且小于当前最小距离，再同时保存距离和三个顶点。持续遍历剩余几何，这样靠后的数组项即使更近也能赢得选择。 [PickDemo.cpp · L227–234](PickDemo.cpp#L227-L234)

```cpp
if (IntersectTriangle(pos, ray, v0, v1, v2, &t, &u, &v) && t > 0.0f && t < dist)
{
    dist  = t;
    found = true;
    triV0 = v0;
    triV1 = v1;
    triV2 = v2;
}
```

### 5. 建立描边缓冲

把三条边写成 AB、BC、CA 共六个位置，只有找到命中才更新这组数据。后续线列表绘制用暖黄色标记勾出三角形，移到空白区时停止提交标记。 [PickDemo.cpp · L239–248](PickDemo.cpp#L239-L248)

## 动手验证

把鼠标从空白处移到桥面，再沿角色轮廓移动。观察金色三角形描边是否始终贴住离相机最近的表面。触屏上可在场景区按下并移动。

**对照实验**　一条射线先在遍历中遇到 t 为 7 的三角形，后遇到 t 为 3 的三角形，最终必须标记后者。若 u 为 0.7、v 为 0.4，即使 t 更小也应被排除。

**排查方法**　上下镜像时检查窗口 Y 轴的翻转。只有部分网格的描边漂移时检查节点全局矩阵。总选到远处时查看最小距离是否在内层循环被重新初始化。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 51_Pick
.\build\examples\Release\51_Pick.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 51 --frames 12
```

## 关联文件

- [主程序](PickDemo.cpp)
- [早期版本的操作动画](../../preview/51_Pick.gif)
- [着色器 51_Pick](../assets/shaders/51_Pick/)
- [Line.vert](../assets/shaders/51_Pick/Line.vert)、[Solid.vert](../assets/shaders/51_Pick/Solid.vert)、[Line.frag](../assets/shaders/51_Pick/Line.frag)、[Solid.frag](../assets/shaders/51_Pick/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 51 --frames 12 --capture
```

检查 `build/validation/51_Pick.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
