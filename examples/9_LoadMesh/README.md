# 9 从 OBJ 载入网格

[全部示例](../README.md) · [上一例](../8_OptimizeVertexIndexBuffer/README.md) · [下一例](../10_Pipelines/README.md)

用 Suzanne 猴头替换手写三角形，观察网格、节点和法线各自的作用。

![9 · 从 OBJ 载入网格 · Windows](../../preview/9_LoadMesh.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![9 · 从 OBJ 载入网格 · Android](../../preview/9_LoadMesh_Android.png)

</details>

## 工作原理

载入 OBJ 后，绘制单位变成网格。位置决定轮廓，法线决定表面对光源的响应。把每个网格和自己的矩阵缓冲、描述符集按相同下标排列，就能在一条命令缓冲中依次提交它们。

## 实现步骤

### 1. 声明输入属性

通过上传命令把文件交给 `DVKModel::LoadFromFile`，只要求位置和法线。此例用纯色材质，不需要纹理坐标。后面创建顶点输入时也要沿用这个顺序。 [9_LoadMesh.cpp · L137–149](9_LoadMesh.cpp#L137-L149)

```cpp
void LoadAssets()
{
    vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

    m_Model = vk_demo::DVKModel::LoadFromFile(
        "assets/models/suzanne.obj",
        m_VulkanDevice,
        cmdBuffer,
        { VertexAttribute::VA_Position, VertexAttribute::VA_Normal }
    );

    delete cmdBuffer;
}
```

### 2. 用包围盒对准主体

根据网格数量建立矩阵数组和缓冲数组。模型初始绕上轴旋转 180 度，相机沿包围盒中心的负 Z 方向退开 37 个单位并看向中心。 [9_LoadMesh.cpp · L420–446](9_LoadMesh.cpp#L420-L446)

### 3. 将资源和网格配对

为每个网格准备描述符集，把对应矩阵缓冲写入绑定 0。描述符池容量要覆盖全部网格，不能只按模型文件的数量分配。 [9_LoadMesh.cpp · L218–245](9_LoadMesh.cpp#L218-L245)

### 4. 逐网格提交

循环里先绑定相同下标的描述符集，再调用网格的 `BindDrawCmd`。切换到下一个部件时，顶点、索引和矩阵三者一起变化。 [9_LoadMesh.cpp · L202–210](9_LoadMesh.cpp#L202-L210)

### 5. 读取表面方向

将法线单位化，用点积做主光，用法线高度调节环境色，用视线夹角增强边缘。鼻尖与耳缘方向差异大，适合观察高光如何移动。 [Studio.glsl · L2–13](../assets/shaders/9_LoadMesh/Studio.glsl#L2-L13)

## 动手验证

开启 AutoRotate，观察耳朵和鼻尖上的明暗，检查模型是否绕自身转动。

**对照实验**　先看面板列出的网格名与三角形数量，再开自动旋转。轮廓在转动，亮斑沿鼻梁向脸侧移动，三角形数量应保持不变。

**排查方法**　轮廓正确而亮部锁在模型上时，检查顶点阶段有没有把法线变到光照使用的空间。部件位置错乱时先核对描述符数组和网格数组的下标。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 9_LoadMesh
.\build\examples\Release\9_LoadMesh.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 9 --frames 12
```

## 关联文件

- [主程序](9_LoadMesh.cpp)
- [着色器 9_LoadMesh](../assets/shaders/9_LoadMesh/)
- [mesh.vert](../assets/shaders/9_LoadMesh/mesh.vert)、[mesh.frag](../assets/shaders/9_LoadMesh/mesh.frag)
- [模型导入](../../Engine/Monkey/Demo/DVKModel.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 9 --frames 12 --capture
```

检查 `build/validation/9_LoadMesh.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 9 --exercise --frames 36 --logs build/validation/options
```
