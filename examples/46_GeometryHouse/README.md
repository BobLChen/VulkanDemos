# 46 几何着色器生成小屋

[全部示例](../README.md) · [上一例](../45_ComputeFrustum/README.md) · [下一例](../47_DebugNormal/README.md)

从少量点输入生成具有屋顶和墙面的彩色图元。

![46 · 几何着色器生成小屋 · Windows](../../preview/46_GeometryHouse.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![46 · 几何着色器生成小屋 · Android](../../preview/46_GeometryHouse_Android.png)

</details>

## 工作原理

输入只有四个点。几何着色器为每个点发射五个顶点，按三角形带拼成墙体和尖顶。片元阶段使用房屋局部坐标画门窗，因此无须给每栋房子单独上传网格和贴图。

## 实现步骤

### 1. 只上传中心点

将四个位置展开成顶点数组，声明位置属性。把输入装配拓扑设为点列表，图形管线同时加载顶点、几何和片元三个阶段。 [GeometryHouseDemo.cpp · L118–158](GeometryHouseDemo.cpp#L118-L158)

### 2. 保留模型空间坐标

顶点阶段先把位置原样交给几何阶段。房屋角点的偏移必须在透视投影之前加入，否则屋顶宽度和墙高就会随屏幕坐标规则变化。 [Point.vert · L3–9](../assets/shaders/46_GeometryHouse/Point.vert#L3-L9)

### 3. 生成一个角点

将局部偏移放大五倍并加到点的位置，再统一乘模型、观察和投影矩阵。局部偏移直接传给片元阶段，图元编号用平坦插值传递，整栋房子的主色保持一致。 [Point.geom · L15–22](../assets/shaders/46_GeometryHouse/Point.geom#L15-L22)

```glsl
void corner(vec2 offset)
{
    local = offset;
    house = gl_PrimitiveIDIn;
    gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix *
                  (gl_in[0].gl_Position + vec4(offset * 5.0, 0.0, 0.0));
    EmitVertex();
}
```

### 4. 排出三角形带

依次发射左右下角、左右檐角和顶点。前四点组成两个三角形，第五点和两个檐角组成屋顶。调用 `EndPrimitive` 后下一栋从新带开始。 [Point.geom · L24–32](../assets/shaders/46_GeometryHouse/Point.geom#L24-L32)

### 5. 绘制窗格与门框

用编号模 4 选择墙色。局部 Y 判断屋檐和屋顶，用到阁楼圆心的距离画圆窗。对横坐标取绝对值，让一套矩形测试同时生成左右窗户。 [Point.frag · L14–33](../assets/shaders/46_GeometryHouse/Point.frag#L14-L33)

## 动手验证

观察分布在四个位置的小屋，逐个检查屋顶尖角和下方矩形的相对位置。

**对照实验**　四个输入点各产生三个三角形，共十二个。把最后一个角点的 Y 从 1.5 调到 1.0，只会压低屋顶，墙面高度和中心点位置都应保持不变。

**排查方法**　只能看到点时核对几何阶段是否加入管线以及设备功能是否开启。门窗在三角形接缝处错位时，检查每次 `EmitVertex` 前是否重新写入所有输出。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 46_GeometryHouse
.\build\examples\Release\46_GeometryHouse.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 46 --frames 12
```

## 关联文件

- [主程序](GeometryHouseDemo.cpp)
- [着色器 46_GeometryHouse](../assets/shaders/46_GeometryHouse/)
- [Point.vert](../assets/shaders/46_GeometryHouse/Point.vert)、[Point.frag](../assets/shaders/46_GeometryHouse/Point.frag)、[Point.geom](../assets/shaders/46_GeometryHouse/Point.geom)

## 单例验证

```powershell
python tools/validate_examples.py --only 46 --frames 12 --capture
```

检查 `build/validation/46_GeometryHouse.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
