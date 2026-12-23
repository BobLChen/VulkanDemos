# 145 三种视频编码会话与质量等级

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Profiles.frag](../assets/shaders/145_VideoEncode/Profiles.frag)

创建 H.264、H.265 和 AV1 编码会话，按各自结构查询第 0 级质量偏好、反馈条目上限、帧内刷新掩码与量化图尺寸。设备声明支持时在会话上启用刷新模式和量化差值图。

![145_VideoEncode · Windows · NVIDIA GeForce RTX 4080 · `H264`](../../preview/145_VideoEncode.png)

Windows · NVIDIA GeForce RTX 4080 · `H264`

## 工作原理

编码能力查询给出可选范围，质量等级查询进一步给出某个等级的配置偏好。帧内刷新、量化差值图和分区反馈分别关系到刷新策略、局部量化调整和统计反馈。它们需要各自查询和解释，单凭一个质量等级数无法推出压缩率。

**设备准备**　从解码换到编码时，先换到编码队列和相应标准的扩展。看 `videoEncodeAV1` 如何启用 AV1，再查每种档次分别支持哪些质量等级。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L26) → [查询和启用特性](Demo.cpp#L29-L92) → [准备资源](Demo.cpp#L94-L129) → [录制命令](Demo.cpp#L224-L253)

## 实现步骤

### 1. 请求编码与可选特性

在视频与编码队列扩展之外，启用维护功能、第二版反馈、帧内刷新、量化图及三种编码标准。这里先确认设备特性，随后还要查询每个编码档次的细节。 [Demo.cpp · L29–92](Demo.cpp#L29-L92)

### 2. 配对每种标准的结构

按 H.264、H.265、AV1 的顺序准备各自的 Main 档次、能力结构和质量属性结构。将各标准的质量属性结构传入 [CreateEncodeSession](Demo.cpp#L131-L210)，三个会话使用相同的申请尺寸。 [Demo.cpp · L94–124](Demo.cpp#L94-L124)

### 3. 串接能力查询

把量化图、帧内刷新、分区反馈和标准专用能力挂在编码能力之后。调用一次通用查询，再从每个扩展结构中取对应字段，避免把全局扩展支持等同于所有档次都支持某个选项。 [Demo.cpp · L138–150](Demo.cpp#L138-L150)

### 4. 选出可用的刷新模式

保存最大质量等级数、每分区反馈上限、刷新掩码和量化图最大宽度。仅当标志允许才开启差值图。若刷新掩码非零，用最低置位选出一种模式传给创建结构。 [Demo.cpp · L173–185](Demo.cpp#L173-L185)

### 5. 查询第零级偏好

质量查询结构初始化为零后只指定视频配置，所以查询的是等级 0。通用结果结构后接标准专用结果。界面中的等级总数取自上一轮能力查询，此处并没有逐级测试画质。 [Demo.cpp · L186–192](Demo.cpp#L186-L192)

```cpp
VkPhysicalDeviceVideoEncodeQualityLevelInfoKHR level{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUALITY_LEVEL_INFO_KHR};
level.pVideoProfile = &codec;
VkVideoEncodeQualityLevelPropertiesKHR props{VK_STRUCTURE_TYPE_VIDEO_ENCODE_QUALITY_LEVEL_PROPERTIES_KHR,
    qualityCaps};
MODERN_CHECK(
    MODERN_INSTANCE(vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR)(m_Gpu, &level, &props));
```

### 6. 建立会话并读出数据

创建会话，按驱动要求绑定内存并保存到列表。菜单索引选中对应会话，面板显示可用等级数、图宽上限、刷新位掩码与反馈容量。 [Demo.cpp · L193–220](Demo.cpp#L193-L220)

### 7. 将等级数画成行

将屏幕纵坐标乘以等级数得到行号。每行的长度由行号与等级数的比值直接计算。移动高光只用于帮助看清图案，不代表当前视频的比特率。 [Profiles.frag · L17–21](../assets/shaders/145_VideoEncode/Profiles.frag#L17-L21)

```glsl
float n = max(1., pc.data.w);
float row = floor(uv.y * n);
float mask = step(.07, fract(uv.y * n)) * step(.06, fract(uv.x * 28.));
float ramp = step(uv.x, .27 + .67 * (row + 1.) / n);
vec3 c = mix(vec3(.1, .53, .94), vec3(1, .54, .21), (row + 1.) / n);
```

## 动手验证

在左上角用 `Mode` 切换 `H264`、`H265`、`AV1`。

每一行代表驱动公布的一个质量等级。柱长按序号排列，不能用来估计压缩率。面板同时显示会话绑定的显存。此例展示编码配置，不生成码流。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `H264` | 1280x720 / 328 KB bound |
| `H265` | 1280x720 / 80 KB bound |
| `AV1` | 1280x720 / 316 KB bound |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　若刷新掩码为二进制 1010，最低置位是 0010，只选择这一项。若质量等级数为 4，图中应有 4 行。再比较实测三档的绑定内存，确认它与柱长使用两组独立数据。

**排查方法**　若某项上限为零，先核对这一编码档次的能力链。检查编码结果和误差时请继续看下一例，这里没有提交视频帧，也没有对输出码流做质量评估。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 145_VideoEncode
.\build\examples\Release\145_VideoEncode.exe
python tools/validate_examples.py --only 145 --exercise --frames 7 --capture
```

主要接口为 `KHR_video_encode_queue / quality levels`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 四种视频解码会话](../144_VideoDecode/README.md) · [下一例 · H.264 单帧编码、解码与误差图](../146_VideoRoundTrip/README.md)
