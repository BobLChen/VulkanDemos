# 21 模板缓冲与遮罩

[全部示例](../README.md) · [上一例](../20_Material/README.md) · [下一例](../22_RenderTarget/README.md)

利用模板值限定后续模型绘制的可见区域。

![21 · 模板缓冲与遮罩 · Windows](../../preview/21_Stencil.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![21 · 模板缓冲与遮罩 · Android](../../preview/21_Stencil_Android.png)

</details>

## 工作原理

模板缓冲可以在屏幕上记下一块区域，再让另一批片元只在标记范围内出现。这里先画角色，再用小屋覆盖到的像素写入模板值 1，最后重画角色的边缘光。最终高亮取决于两个轮廓的屏幕交集。

## 实现步骤

### 1. 清空标记

每帧把深度清到 1、模板清到 0。这样角色或相机移动后，上一帧房屋留下的区域不会参与新一帧的测试。 [StencilDemo.cpp · L352–363](StencilDemo.cpp#L352-L363)

### 2. 设置房屋写入规则

正反面使用相同状态。比较始终通过，参考值设为 1，深度失败和成功分支都执行替换。这里记录的是小屋覆盖区域，不能只看最后可见的颜色。 [StencilDemo.cpp · L256–265](StencilDemo.cpp#L256-L265)

### 3. 设置高亮读取规则

角色的附加管线只接受模板等于 1 的片元，同时关闭深度测试。这样即使房屋在前，也可以看到位于标记范围内的角色轮廓。 [StencilDemo.cpp · L313–323](StencilDemo.cpp#L313-L323)

```cpp
VkPipelineDepthStencilStateCreateInfo& depthStencilState = m_RayMaterial->pipelineInfo.depthStencilState;
depthStencilState.stencilTestEnable = VK_TRUE;
depthStencilState.back.reference    = 1;
depthStencilState.back.writeMask    = 0xFF;
depthStencilState.back.compareMask  = 0xFF;
depthStencilState.back.compareOp    = VK_COMPARE_OP_EQUAL;
depthStencilState.back.failOp       = VK_STENCIL_OP_KEEP;
depthStencilState.back.depthFailOp  = VK_STENCIL_OP_KEEP;
depthStencilState.back.passOp       = VK_STENCIL_OP_REPLACE;
depthStencilState.front             = depthStencilState.back;
depthStencilState.depthTestEnable   = VK_FALSE;
```

### 4. 保持三次绘制的次序

先交给普通角色材质，再画房屋各材质组，最后用轮廓材质重画角色网格。模板测试依赖之前写下的值，交换后两步会破坏结果。 [StencilDemo.cpp · L397–422](StencilDemo.cpp#L397-L422)

### 5. 让掠射角发亮

把视线与法线的点积限制在零到一，用一减它并取幂。正对相机处趋暗，接近侧面时趋亮，幂次越高，明显发光的区域越窄。 [ray.frag · L16–23](../assets/shaders/21_Stencil/ray.frag#L16-L23)

## 动手验证

调整 Position 和 Scale，让遮罩与小屋重叠。再改变 Color 和 Pow，观察轮廓附近的变化。

**对照实验**　将角色从屋外移进屋内，观察轮廓何时出现。固定位置，取点积 0.5，幂从 1 增到 4 后高亮系数由 0.5 降到 0.0625。

**排查方法**　房屋外也出现高亮时看清除值、比较运算和掩码。完全看不到高亮时，先确认变换后两物体在屏幕上重合，再检查深度测试是否仍在拒绝片元。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 21_Stencil
.\build\examples\Release\21_Stencil.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 21 --frames 12
```

## 关联文件

- [主程序](StencilDemo.cpp)
- [着色器 21_Stencil](../assets/shaders/21_Stencil/)
- [obj.vert](../assets/shaders/21_Stencil/obj.vert)、[ray.vert](../assets/shaders/21_Stencil/ray.vert)、[obj.frag](../assets/shaders/21_Stencil/obj.frag)、[ray.frag](../assets/shaders/21_Stencil/ray.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 21 --frames 12 --capture
```

检查 `build/validation/21_Stencil.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
