# 53 计算着色器屏幕空间环境光遮蔽

[全部示例](../README.md) · [上一例](../52_HDRPipeline/README.md) · [下一例](../54_ThreadedRendering/README.md)

利用屏幕深度估计接触阴影，观察小屋墙角和屋檐下的遮蔽。

![53 · 计算着色器屏幕空间环境光遮蔽 · Windows](../../preview/53_SSAO.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![53 · 计算着色器屏幕空间环境光遮蔽 · Android](../../preview/53_SSAO_Android.png)

</details>

## 工作原理

屏幕空间环境光遮蔽利用相邻像素的深度估计当前表面附近有多少空间被挡住。墙根和窗沿附近往往有更多近处遮挡者，因而比开阔平面更暗。算法只能使用当前视角已经保留下来的可见深度。

## 实现步骤

### 1. 画出依赖顺序

场景先写颜色与深度，随后准备分块深度、计算遮蔽、模糊并上采样，最后合成。每次计算之后的屏障都指定下一位消费者，最后一次需要让片元阶段可读。 [SSAODemo.cpp · L528–535](SSAODemo.cpp#L528-L535)

```cpp
ScenePass(commandBuffer);
PrepareDepthPass(commandBuffer);
FinishComputePass(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
ComputeAoPass(commandBuffer);
FinishComputePass(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
BlurAndUpsamplePass(commandBuffer);
FinishComputePass(commandBuffer, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
CombinePass(commandBuffer, backBufferIndex);
```

### 2. 整理深度

将投影深度线性化并暂存到工作组共享内存。降采样后按像素低位选择数组层，把邻近模式相同的采样点排到同一层，为后面的分组访问准备数据。 [DepthPrepare.comp · L31–69](../assets/shaders/53_SSAO/DepthPrepare.comp#L31-L69)

### 3. 确定邻域权重

由视场角、屏幕直径与纹理宽度换算厚度比例。按轴向、对角、L 形采样覆盖的对称位置计算权重，再按总权重归一化。派发的 Z 维对应深度图数组层。 [SSAODemo.cpp · L583–642](SSAODemo.cpp#L583-L642)

### 4. 比较成对样本

围绕中心深度读取相对方向上的样本，用厚度与距离对影响做限制。合并多个方向的结果，降低只在一侧采样时带来的方向偏差。 [ComputeAO.comp · L34–66](../assets/shaders/53_SSAO/ComputeAO.comp#L34-L66)

### 5. 恢复原始分辨率

对低分辨率遮蔽进行过滤和上采样，用深度关系约束跨边界混合。写回输出前检查目标像素，使边缘不会因为工作组向上取整而越界。 [AoBlurUpsample.comp · L139–168](../assets/shaders/53_SSAO/AoBlurUpsample.comp#L139-L168)

### 6. 把遮蔽用于场景

模式 0 将原图乘遮蔽系数，模式 1 只显示原图，模式 2 单独显示灰度系数。分开观察可以排除材质本身偏暗造成的误判。 [combine.frag · L17–34](../assets/shaders/53_SSAO/combine.frag#L17-L34)

## 动手验证

把 Model 依次设为 0、1、2，分别查看合成、原图和遮蔽。调整 Screenspace Diameter 对比阴影宽度。

**对照实验**　在窗沿固定同一个像素，若原图一个通道为 0.8、遮蔽为 0.6，合成应约为 0.48。增加 Screenspace Diameter，再比较墙角暗区的宽度。

**排查方法**　轮廓周围出现黑边时先查上采样的深度权重。若整幅图随远近裁面改变而失真，检查线性化参数和投影矩阵是否来自同一相机。

## 构建与运行

当前 CMake 在 Apple 平台跳过此目标。

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 53_SSAO
.\build\examples\Release\53_SSAO.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 53 --frames 12
```

## 关联文件

- [主程序](SSAODemo.cpp)
- [早期版本的操作动画](../../preview/53_SSAO.gif)
- [着色器 53_SSAO](../assets/shaders/53_SSAO/)

## 单例验证

```powershell
python tools/validate_examples.py --only 53 --frames 12 --capture
```

检查 `build/validation/53_SSAO.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Model`（0、1、2）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 53 --exercise --frames 36 --logs build/validation/options
```
