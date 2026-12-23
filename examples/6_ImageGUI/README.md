# 6 用界面控制三角形

[全部示例](../README.md) · [上一例](../5_OptimizeCommandBuffer/README.md) · [下一例](../7_UniformBuffer/README.md)

让控件实际改变模型旋转和渲染通道的清屏颜色。

![6 · 用界面控制三角形 · Windows](../../preview/6_ImageGUI.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![6 · 用界面控制三角形 · Android](../../preview/6_ImageGUI_Android.png)

</details>

## 工作原理

一个窗口里有两种更新。模型矩阵属于缓冲里的数据，改数值即可。渲染通道的清屏色写在命令里，改变它需要重新录制。界面还会影响鼠标输入应该交给谁。

## 实现步骤

### 1. 准备界面

创建 `ImageGUIContext` 并初始化字体资源，退出时释放上下文。字体纹理和绘制管线都需要在设备仍然有效时清理。 [Triangle.cpp · L431–442](Triangle.cpp#L431-L442)

### 2. 读入用户操作

在界面帧中读取自动旋转、角速度和清屏色。重置按钮同时恢复模型姿态和开关，避免刚归零就被下一次更新转走。 [Triangle.cpp · L110–134](Triangle.cpp#L110-L134)

### 3. 决定是否重录

当界面返回绘制命令需要更新，或用户改变清屏色时，重新生成各帧缓冲的命令。只更新角度不需要改变绘制指令的形状。 [Triangle.cpp · L134–142](Triangle.cpp#L134-L142)

```cpp
    m_GUI->EndFrame();

    if (m_GUI->Update() || colorChanged)
    {
        SetupCommandBuffers();
    }

    return hovered;
}
```

### 4. 分配输入

先更新面板并取得悬停状态。鼠标正在操作控件时，跳过本帧的相机输入，再根据滑块和时间步更新统一缓冲。 [Triangle.cpp · L93–108](Triangle.cpp#L93-L108)

### 5. 叠加界面

先画索引三角形，再在同一个渲染通道里提交界面绘制列表，最后结束通道。这样控件位于模型前方，背景仍受调色器控制。 [Triangle.cpp · L189–199](Triangle.cpp#L189-L199)

## 动手验证

打开 AutoRotate，先后把 Degrees per second 拖到正值和负值。修改 Clear color，再点 Reset rotation，检查三角形回正并停止。

**对照实验**　将转速设成 90 度每秒运行约一秒，再将它改成负值。比较三角形转回正面的方向。关闭自动旋转后继续改背景色，模型应停在原来的角度。

**排查方法**　滑块读数改变但背景不动时，检查 `colorChanged` 是否走到重录分支。拖控件时相机也转动，则检查悬停判断是否先于相机更新。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 6_ImageGUI
.\build\examples\Release\6_ImageGUI.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 6 --frames 12
```

## 关联文件

- [主程序](Triangle.cpp)
- [着色器 2_Triangle](../assets/shaders/2_Triangle/)
- [triangle.vert](../assets/shaders/2_Triangle/triangle.vert)、[triangle.frag](../assets/shaders/2_Triangle/triangle.frag)
- [界面渲染器](../../Engine/Monkey/Demo/ImageGUIContext.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 6 --frames 12 --capture
```

检查 `build/validation/6_ImageGUI.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 6 --exercise --frames 36 --logs build/validation/options
```
