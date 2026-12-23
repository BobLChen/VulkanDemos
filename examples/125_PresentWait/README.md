# 125 呈现编号、等待和逐帧围栏

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Sweep.frag](../assets/shaders/125_PresentWait/Sweep.frag)

为每帧关联独立编号，用呈现围栏确认交换链图像相关资源可回收。另两档调用对应版本的等待接口。创建交换链前查询表面是否支持第二版编号和等待，缺失时明确提示并使用第一版。

![125_PresentWait · Windows · NVIDIA GeForce RTX 4080 · `Fence`](../../preview/125_PresentWait.png)

Windows · NVIDIA GeForce RTX 4080 · `Fence`

## 工作原理

一帧有多个完成时刻。渲染提交结束、呈现操作不再需要关联资源、指定编号满足呈现等待条件，各有对应的同步方式。本例给一次呈现同时挂上围栏和编号，先回收围栏，再根据模式决定是否按编号继续等。旋转图案有助于辨认帧，实际路径由状态文字确认。

**设备准备**　将 `presentId` 与 `presentWait` 配成一组，再看 `presentId2` 与 `presentWait2`。沿同一个编号跟踪呈现请求和等待操作，避免把绘制完成误认成呈现完成。

按执行顺序阅读　[版本与扩展](Demo.cpp#L10-L46) → [查询和启用特性](Demo.cpp#L49-L112) → [准备资源](Demo.cpp#L114-L135) → [录制命令](Demo.cpp#L137-L165)

## 实现步骤

### 1. 准备两代接口

请求两组呈现编号与等待功能，并开启交换链维护特性来使用呈现围栏。设备支持某个功能后，还需要判断它是否适合当前窗口表面。 [Demo.cpp · L10–46](Demo.cpp#L10-L46)

### 2. 查询表面并传入标志

在创建交换链前把第二版编号与等待能力接入表面查询链。仅在查询成功且两项均支持时，同时写入两个创建标志。保留布尔值供录制和等待阶段共同使用。 [Demo.cpp · L26–41](Demo.cpp#L26-L41)

### 3. 固定编号和围栏的存储

创建一个未发信号的围栏。两版编号结构都指向同一个成员变量 `m_Serial`，三个结构都只描述一条交换链。这些地址在实际呈现之前必须保持有效。 [Demo.cpp · L114–131](Demo.cpp#L114-L131)

### 4. 把当前帧接到呈现链

先递增编号，再从当前档位和表面能力推导是否使用第二版结构。把选中的编号接到围栏后面，将链头交给交换链供下一次呈现使用。 [Demo.cpp · L139–142](Demo.cpp#L139-L142)

```cpp
++m_Serial;
const bool second = m_Mode == 2 && m_Version2;
m_Fence.pNext = second ? static_cast<const void*>(&m_Id2) : static_cast<const void*>(&m_Id);
GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Fence);
```

### 5. 等待并复用围栏

先以两秒为上限等待呈现围栏。成功后才重置它，供下一帧重复使用。这个逐帧等待的安排便于观察同步次序，也会减少并行在途帧数。 [Demo.cpp · L169–173](Demo.cpp#L169-L173)

### 6. 按同一编号等待

第二版把编号和超时时间装进信息结构，第一版直接通过函数参数传入。Fence 档跳过这两条分支。最后检查编号是否恰好比从零开始的帧号大 1。 [Demo.cpp · L174–184](Demo.cpp#L174-L184)

```cpp
if (second)
{
    VkPresentWait2InfoKHR info{VK_STRUCTURE_TYPE_PRESENT_WAIT_2_INFO_KHR};
    info.presentId = m_Serial;
    info.timeout = limit;
    MODERN_CHECK(MODERN_DEVICE(vkWaitForPresent2KHR)(m_Device, chain, &info));
}
else if (m_Mode != 0)
{
    MODERN_CHECK(MODERN_DEVICE(vkWaitForPresentKHR)(m_Device, chain, m_Serial, limit));
}
```

## 动手验证

在左上角用 `Mode` 切换 `Fence`、`Present wait`、`Present wait 2`。

观察雷达与逐帧递增的 ID。围栏表示资源的可回收性，等待接口关注呈现进度，二者不等价于屏幕实际发光时刻。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `Fence` | ID 1 / fence |
| `Present wait` | ID 2 / wait 1 |
| `Present wait 2` | ID 3 / wait 2 |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　在本次首轮日志中找到 ID 1、2、3，分别对应围栏、第一版和第二版等待。若另一台设备第三档显示 `wait 1 only`，回到创建回调查看两个表面能力的交集。

**排查方法**　等待超时时，先确认等待目标等于刚交给呈现的编号，再确认第二版结构与创建标志配套。不要用渲染命令的提交围栏替代这里挂在呈现链上的围栏。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 125_PresentWait
.\build\examples\Release\125_PresentWait.exe
python tools/validate_examples.py --only 125 --exercise --frames 7 --capture
```

主要接口为 `Present ID / wait 1 + 2 / swapchain maintenance`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 三维图像切片视图与通用布局](../124_VolumeViews/README.md) · [下一例 · 动态呈现模式与刷新间隔查询](../126_PresentModes/README.md)
