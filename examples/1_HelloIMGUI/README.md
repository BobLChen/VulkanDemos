# 1 ImGui 窗口与 Vulkan 呈现

[全部示例](../README.md) · [下一例](../2_Triangle/README.md)

从空窗口开始，观察一帧中的控件状态怎样变成 Vulkan 绘制命令。

![1 · ImGui 窗口与 Vulkan 呈现 · Windows](../../preview/1_HelloIMGUI.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![1 · ImGui 窗口与 Vulkan 呈现 · Android](../../preview/1_HelloIMGUI_Android.png)

</details>

## 工作原理

ImGui 每帧根据当前值生成一张绘制列表。滑块能在下一帧保留数值，是因为程序把进度、颜色和开关存在示例对象里。仪表盘、进度条和百分比共用同一个浮点数，适合追踪一次输入如何变成像素。

## 实现步骤

### 1. 创建界面资源

初始化公共渲染对象，加载字体并让界面持有绘制所需的资源。把长期存在的资源留在初始化阶段，避免拖动滑块时反复创建。 [main.cpp · L16–23](main.cpp#L16-L23)

### 2. 安排每帧顺序

取得交换链图像索引后才开始新帧。仪表盘先读进度，控制面板随后处理输入，因此拖动时表盘最多晚一帧反映新值。最后更新绘制数据并提交同一个索引。 [main.cpp · L27–40](main.cpp#L27-L40)

```cpp
int32 index;
if (!AcquireBackbufferIndex(index)) {
    return;
}

m_GUI.StartFrame(delta);
DrawGauge(time);
DrawControls();
m_GUI.EndFrame();
m_GUI.Update();

// The clear color and the ImGui draw list can both change every frame.
RecordFrame(index);
Present(index);
```

### 3. 把进度换成角度

用圆心和半径把极坐标转换成屏幕点。循环画 120 根刻度，序号小于 `Progress × 120` 时点亮。金色指针转过的角度等于进度乘一周，中间的波线还叠加了时间。 [main.cpp · L62–84](main.cpp#L62-L84)

### 4. 共享交互状态

复选框接收成员变量地址，浮窗右上角的关闭按钮和面板上的开关因此会同步。清屏颜色独立保存，调色时不需要重建刻度几何。 [main.cpp · L99–119](main.cpp#L99-L119)

### 5. 录入绘制

用用户选择的颜色填写清除值，在开始和结束渲染通道之间调用 `BindDrawCmd`。这一步把界面顶点、索引与裁剪区域变成 Vulkan 命令。 [main.cpp · L125–146](main.cpp#L125-L146)

## 动手验证

勾选 Another Window，拖动 Progress，再修改 Clear color。子窗口可独立关闭，背景和计数应在操作后保持新值。

**对照实验**　把 Progress 设为 0.25，松手后应亮起 30 根刻度，中心显示 25%。再打开 Another Window 并从浮窗内关闭它，确认表盘没有重置。

**排查方法**　数字会动但没有表盘时检查生成列表与 `EndFrame` 的先后。整个窗口空白时先确认获取图像成功，再核对录制和提交使用的帧缓冲索引。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 1_HelloIMGUI
.\build\examples\Release\1_HelloIMGUI.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 1 --frames 12
```

## 关联文件

- [主程序](main.cpp)
- [内嵌着色器](../../Engine/Monkey/Demo/ImageGUIContext.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 1 --frames 12 --capture
```

检查 `build/validation/1_HelloIMGUI.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Another Window`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 1 --exercise --frames 36 --logs build/validation/options
```
