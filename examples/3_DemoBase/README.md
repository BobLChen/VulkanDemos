# 3 提取公共渲染流程

[全部示例](../README.md) · [上一例](../2_Triangle/README.md) · [下一例](../4_OptimizeBuffer/README.md)

用 DemoBase 重现 2 号的画面，找出示例代码和引擎之间的职责边界。

![3 · 提取公共渲染流程 · Windows](../../preview/3_DemoBase.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![3 · 提取公共渲染流程 · Android](../../preview/3_DemoBase_Android.png)

</details>

## 工作原理

第 2 例把设备、交换链、帧缓冲、提交和网格都放在一个类中。本例把每帧重复的工作交给 `DemoBase`，保留决定画什么的缓冲、描述符和图形管线。理解边界的办法是跟踪同一个交换链索引。

## 实现步骤

### 1. 建立依赖

先准备基类提供的设备和默认渲染资源，再建立示例的顶点、索引、统一缓冲和描述符。管线依赖渲染通道和布局，命令录制排在资源创建之后。 [Triangle.cpp · L32–48](Triangle.cpp#L32-L48)

### 2. 预录制场景

为每张交换链图像选择匹配的帧缓冲。依次绑定描述符、图形管线、顶点和索引，再画背景和三角形。这里记录的是缓冲句柄。 [Triangle.cpp · L131–190](Triangle.cpp#L131-L190)

### 3. 缩短帧循环

先处理相机和矩阵。取得图像失败时立即退出本帧，成功时把返回的索引原样交给基类。只更新矩阵内容时可以继续使用之前录好的命令。 [Triangle.cpp · L120–129](Triangle.cpp#L120-L129)

```cpp
void Draw(float time, float delta)
{
    m_ViewCamera.Update(time, delta);
    UpdateUniformBuffers(time, delta);
    int32 bufferIndex;
    if (!AcquireBackbufferIndex(bufferIndex)) {
        return;
    }
    DemoBase::Present(bufferIndex);
}
```

### 4. 找到真正提交点

从获取图像的信号量追到提交结构体，再看该索引对应的栅栏何时重置和等待。基类维护交换链状态，示例只需给出正确的绘制命令。 [DemoBase.cpp · L72–108](../../Engine/Monkey/Demo/DemoBase.cpp#L72-L108)

### 5. 反向释放

先销毁示例自己的管线、描述符和缓冲等资源，再结束公共渲染流程。用创建顺序倒推销毁顺序，可以避免引用已经失效的设备对象。 [Triangle.cpp · L50–59](Triangle.cpp#L50-L59)

## 动手验证

与 2 号并排运行，观察顶点颜色和旋转方向。再比较两个 Draw 函数里的提交代码。

**对照实验**　同时打开 2、3 号的 `Draw`，标出获取、提交、等待、呈现四个动作。给基类提交点加断点，连续记下三个索引，核对它们各自选择的命令缓冲。索引无须单调递增。

**排查方法**　偶尔一帧画错时，检查是否把循环帧数当成了交换链索引。若画面静止，先看 `UpdateUniformBuffers` 是否写入了描述符当前指向的缓冲。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 3_DemoBase
.\build\examples\Release\3_DemoBase.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 3 --frames 12
```

## 关联文件

- [主程序](Triangle.cpp)
- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 3 --frames 12 --capture
```

检查 `build/validation/3_DemoBase.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
