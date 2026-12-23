# 47 法线方向可视化

[全部示例](../README.md) · [上一例](../46_GeometryHouse/README.md) · [下一例](../48_GeometryOmniShadow/README.md)

将猴头表面的法线绘制成短线，辅助检查网格和变换。

![47 · 法线方向可视化 · Windows](../../preview/47_DebugNormal.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![47 · 法线方向可视化 · Android](../../preview/47_DebugNormal_Android.png)

</details>

## 工作原理

法线是一条附着在表面上的方向。把它画出来时，需要一个起点、一个沿单位法线移动的终点。本例先绘制实体网格，再把同一份三角形交给几何着色器，为每个顶点生成一段独立的双色线。

## 实现步骤

### 1. 准备两种材质

加载包含位置和法线的模型。实体材质负责表面，线段材质额外使用几何阶段。它们共享网格数据，几何着色器能直接读取三个角点的属性。 [DebugNormalDemo.cpp · L114–173](DebugNormalDemo.cpp#L114-L173)

### 2. 计算输出容量

输入拓扑是三角形，输出是折线带。每个三角形有三个角点，每个角点产生两个端点，因此 `max_vertices` 设为 6。共享顶点会随不同输入三角形重复出现。 [Line.geom · L3–14](../assets/shaders/47_DebugNormal/Line.geom#L3-L14)

### 3. 放置线段根部

逐个取得当前角点的位置和法线。先用完整的模型、观察和投影矩阵变换原位置，给起点写入青色后发射。这端应贴在表面。 [Line.geom · L23–31](../assets/shaders/47_DebugNormal/Line.geom#L23-L31)

### 4. 指示法线方向

把归一化法线乘长度后加到原位置，再执行相同的矩阵变换。终点写成橙色。每发完两个顶点立刻结束图元，避免相邻法线之间多出连接线。 [Line.geom · L33–37](../assets/shaders/47_DebugNormal/Line.geom#L33-L37)

```glsl
gl_Position = uboMVP.projectionMatrix * uboMVP.viewMatrix * uboMVP.modelMatrix * vec4(position + normalize(normal) * normalLength, 1.0);
outColor = vec3(1.0, 0.55, 0.16);
EmitVertex();

EndPrimitive();
```

### 5. 重画同一网格

第一轮绑定实体管线和各网格矩阵，第二轮改绑线段管线并再次绘制。通过深度关系可以辨认哪些法线朝向观察者。 [DebugNormalDemo.cpp · L219–253](DebugNormalDemo.cpp#L219-L253)

## 动手验证

观察脸颊、耳廓和鼻尖上的线段方向，转动相机检查是否存在朝向内部的异常法线。

**对照实验**　在鼻尖找到一个青色根部和橙色端点。临时把 `normalLength` 从 1 改为 2，根部应留在原地，端点离表面更远。观察背面的线是否被实体遮住。

**排查方法**　线段串成三角网时检查 `EndPrimitive` 所处的循环层级。根部悬空时比对两条管线使用的模型矩阵，以及顶点位置是否被重复投影。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 47_DebugNormal
.\build\examples\Release\47_DebugNormal.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 47 --frames 12
```

## 关联文件

- [主程序](DebugNormalDemo.cpp)
- [着色器 47_DebugNormal](../assets/shaders/47_DebugNormal/)
- [Line.vert](../assets/shaders/47_DebugNormal/Line.vert)、[Normal.vert](../assets/shaders/47_DebugNormal/Normal.vert)、[Line.frag](../assets/shaders/47_DebugNormal/Line.frag)、[Line.geom](../assets/shaders/47_DebugNormal/Line.geom)、[Normal.frag](../assets/shaders/47_DebugNormal/Normal.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 47 --frames 12 --capture
```

检查 `build/validation/47_DebugNormal.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
