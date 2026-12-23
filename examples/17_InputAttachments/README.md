# 17 输入附件与子通道

[全部示例](../README.md) · [上一例](../16_OptimizeShaderAndLayout/README.md) · [下一例](../18_DeferredShading/README.md)

在一次渲染通道内生成多个附件，再从当前像素读取它们。

![17 · 输入附件与子通道 · Windows](../../preview/17_InputAttachments.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![17 · 输入附件与子通道 · Android](../../preview/17_InputAttachments_Android.png)

</details>

## 工作原理

一次渲染通道里可以先写附件，再从下一个子通道按当前像素读取。这里的小屋只画一次，颜色、法线和深度来自同一批片元。切换输出时，全屏片元程序选择其中一个结果交给交换链。

## 实现步骤

### 1. 分配每帧的附件

按交换链图像数准备颜色、法线和深度。法线附件采用八位无符号归一化格式。要保存负分量，写入前就要把范围从负一到一映射到零到一。 [InputAttachments.cpp · L140–186](InputAttachments.cpp#L140-L186)

### 2. 打包表面方向

把单位法线乘 0.5 后加 0.5，同时把光照后的颜色写到另一输出。若先写入无符号附件再做映射，原先小于零的值已经被截断。 [obj.frag · L11–16](../assets/shaders/17_InputAttachments/obj.frag#L11-L16)

```glsl
void main()
{
    vec3 n = normalize(inNormal);
    outNormal = vec4(n * 0.5 + 0.5, 1.0);
    outFragColor = vec4(studioLight(n, vec3(0.86, 0.69, 0.48), 0.18), 1.0);
}
```

### 3. 区分两套编号

帧缓冲的附件 0 留给最终画面。输入引用依次指向附件 1、2、3，片元阶段用的是引用数组中的索引 0、1、2。对照颜色、法线和深度逐个核实。 [InputAttachments.cpp · L249–269](InputAttachments.cpp#L249-L269)

### 4. 声明子通道依赖

从颜色写入与早晚深度测试建立到下一子通道片元读取的依赖。按区域同步使同一位置的输入能读到本次几何阶段留下的值。 [DemoBase.cpp · L50–69](../../Engine/Monkey/Demo/DemoBase.cpp#L50-L69)

### 5. 转入读取阶段

画完网格后调用 `vkCmdNextSubpass`，切换到全屏管线和本帧的输入描述符。片元直接执行 `subpassLoad`，不需要另建采样器或提供邻域 UV。 [InputAttachments.cpp · L498–515](InputAttachments.cpp#L498-L515)

### 6. 显示选中的值

索引 0 输出颜色，1 把深度复制到各通道，2 直接显示已经编码过的法线。默认打开法线视图，颜色块的分界对应表面朝向变化。 [quad.frag · L17–29](../assets/shaders/17_InputAttachments/quad.frag#L17-L29)

## 动手验证

在 Attachment 中切换 Color、Depth 和 Normal。在深度模式下改变 Z-Near 与 Z-Far，观察明暗分布。

**对照实验**　取世界法线 (0, 1, 0)，编码后应接近 (0.5, 1, 0.5)，因此朝上的平面偏绿。再看朝向负 Z 的墙面，蓝分量应较低。切到颜色图确认轮廓位置没有改变。

**排查方法**　某一幅输出全空时沿帧缓冲顺序、输入引用数组、描述符绑定、着色器输入索引逐级检查。深度图近乎全白时，调大近裁面以分辨透视深度的分布。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 17_InputAttachments
.\build\examples\Release\17_InputAttachments.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 17 --frames 12
```

## 关联文件

- [主程序](InputAttachments.cpp)
- [着色器 17_InputAttachments](../assets/shaders/17_InputAttachments/)
- [obj.vert](../assets/shaders/17_InputAttachments/obj.vert)、[quad.vert](../assets/shaders/17_InputAttachments/quad.vert)、[obj.frag](../assets/shaders/17_InputAttachments/obj.frag)、[quad.frag](../assets/shaders/17_InputAttachments/quad.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 17 --frames 12 --capture
```

检查 `build/validation/17_InputAttachments.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Attachment`（0、1、2）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 17 --exercise --frames 36 --logs build/validation/options
```
