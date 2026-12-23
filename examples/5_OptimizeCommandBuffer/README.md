# 5 封装一次性传输命令

[全部示例](../README.md) · [上一例](../4_OptimizeBuffer/README.md) · [下一例](../6_ImageGUI/README.md)

将几何上传与反复执行的绘制命令分开，观察 DVKCommandBuffer 负责的工作。

![5 · 封装一次性传输命令 · Windows](../../preview/5_OptimizeCommandBuffer.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![5 · 封装一次性传输命令 · Android](../../preview/5_OptimizeCommandBuffer_Android.png)

</details>

## 工作原理

一次性上传有两个独立的生存期。命令缓冲从开始录制到提交并等待完成，暂存数据从 CPU 填入到 GPU 完成复制。用 `DVKCommandBuffer` 统一处理前者，调用者仍要管好源缓冲的释放时机。

## 实现步骤

### 1. 整理输入

写出和 4 号一致的顶点、索引与字节数。让两版使用相同输入，方便把差异定位到命令管理上。 [Triangle.cpp · L381–402](Triangle.cpp#L381-L402)

### 2. 配对源与目标

为每类数据各建一个主机可写的传输源和一个设备本地的传输目的。最终用途还要分别包含顶点和索引标志。 [Triangle.cpp · L403–428](Triangle.cpp#L403-L428)

### 3. 合并录制

通过设备和命令池创建临时包装对象。调用 `Begin` 后在同一条命令缓冲中录入两次复制，再结束和提交。两个复制操作共享一次提交开销。 [Triangle.cpp · L430–441](Triangle.cpp#L430-L441)

```cpp
vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);
cmdBuffer->Begin();

VkBufferCopy copyRegion = {};
copyRegion.size = vertices.size() * sizeof(Vertex);
vkCmdCopyBuffer(cmdBuffer->cmdBuffer, vertStaging->buffer, m_VertexBuffer->buffer, 1, &copyRegion);

copyRegion.size = indices.size() * sizeof(uint16);
vkCmdCopyBuffer(cmdBuffer->cmdBuffer, idexStaging->buffer, m_IndexBuffer->buffer, 1, &copyRegion);

cmdBuffer->End();
cmdBuffer->Submit();
```

### 4. 确定回收点

这里按同步上传的方式调用 `Submit`，返回后销毁临时命令与暂存资源。若以后改为异步队列，要把回收推迟到对应的完成信号到达。 [Triangle.cpp · L440–446](Triangle.cpp#L440-L446)

### 5. 检查使用端

正常绘制命令仍然使用设备本地缓冲。录制场景时不用再知道上传命令是如何分配或等待的，矩阵依然有自己的更新通路。 [Triangle.cpp · L98–157](Triangle.cpp#L98-L157)

## 动手验证

观察三角形旋转，再对照 4 号的上传代码。确认临时缓冲在传输结束后才释放。

**对照实验**　在两次 `vkCmdCopyBuffer` 和 `Submit` 处设断点。初始化时预期命中两次复制、一次上传提交，旋转过程中不应每帧重新上传顶点。

**排查方法**　仅在启动或切换设备时出现随机花屏，先检查暂存缓冲是否比复制命令先释放，再检查临时命令池所属的队列族和提交队列是否一致。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 5_OptimizeCommandBuffer
.\build\examples\Release\5_OptimizeCommandBuffer.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 5 --frames 12
```

## 关联文件

- [主程序](Triangle.cpp)
- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [命令缓冲](../../Engine/Monkey/Demo/DVKCommand.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 5 --frames 12 --capture
```

检查 `build/validation/5_OptimizeCommandBuffer.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
