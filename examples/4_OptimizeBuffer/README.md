# 4 统一缓冲区管理

[全部示例](../README.md) · [上一例](../3_DemoBase/README.md) · [下一例](../5_OptimizeCommandBuffer/README.md)

把三角形的内存分配、绑定和映射交给 DVKBuffer。

![4 · 统一缓冲区管理 · Windows](../../preview/4_OptimizeBuffer.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![4 · 统一缓冲区管理 · Android](../../preview/4_OptimizeBuffer_Android.png)

</details>

## 工作原理

选择缓冲的关键是数据更新频率。顶点和索引只上传一次，适合先写主机可见的暂存区再复制到设备本地。矩阵每帧写入，保留映射可以省去重复申请和解除映射的调用。

## 实现步骤

### 1. 计算上传大小

分别用顶点元素数和索引元素数乘各自的元素大小。创建两个可作传输源的暂存缓冲，把数组初值传给 `DVKBuffer`。 [Triangle.cpp · L400–432](Triangle.cpp#L400-L432)

### 2. 分配最终缓冲

目标需要传输目的用途，还要分别允许顶点读取和索引读取。设备本地内存接收复制结果，后续帧只绑定这两块目标。 [Triangle.cpp · L435–449](Triangle.cpp#L435-L449)

### 3. 指定复制区间

用两个 `VkBufferCopy` 区间分别搬运顶点和索引。每次更新复制字节数，源、目的偏移以字节为单位。提交完成后才能回收暂存资源。 [Triangle.cpp · L460–468](Triangle.cpp#L460-L468)

```cpp
ZeroVulkanStruct(cmdBufferBeginInfo, VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
VERIFYVULKANRESULT(vkBeginCommandBuffer(xferCmdBuffer, &cmdBufferBeginInfo));

VkBufferCopy copyRegion = {};
copyRegion.size = vertices.size() * sizeof(Vertex);
vkCmdCopyBuffer(xferCmdBuffer, vertStaging->buffer, m_VertexBuffer->buffer, 1, &copyRegion);

copyRegion.size = indices.size() * sizeof(uint16);
vkCmdCopyBuffer(xferCmdBuffer, idexStaging->buffer, m_IndexBuffer->buffer, 1, &copyRegion);
```

### 4. 映射频繁更新的数据

创建主机可见且一致的统一缓冲。初始化时映射，退出时解除。映射的生存期跨越多帧，写入时仍要避开 GPU 尚未读完的区域。 [Triangle.cpp · L378–397](Triangle.cpp#L378-L397)

### 5. 刷新矩阵

在 CPU 端构造本帧的模型、观察、投影数据，再通过 `CopyFrom` 写到已映射地址。指向这块内存的描述符保持有效。 [Triangle.cpp · L368–376](Triangle.cpp#L368-L376)

## 动手验证

检查三角形是否稳定旋转。对照 3 号的缓冲创建函数，找出保留映射的矩阵缓冲和一次性的上传缓冲。

**对照实验**　三个顶点各 6 个 float，共 72 字节。用调试器再算一次索引数组的实际字节数，并在两次复制处核对 `size`。进入下一帧应只看到矩阵更新。

**排查方法**　出现破碎三角形时优先检查是否把元素数当成了字节数。移植到非一致内存时，还需在提交前按设备要求刷新 CPU 写入的范围。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 4_OptimizeBuffer
.\build\examples\Release\4_OptimizeBuffer.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 4 --frames 12
```

## 关联文件

- [主程序](Triangle.cpp)
- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [缓冲封装](../../Engine/Monkey/Demo/DVKBuffer.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 4 --frames 12 --capture
```

检查 `build/validation/4_OptimizeBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
