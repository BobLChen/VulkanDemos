# 144 四种视频解码会话

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Profiles.frag](../assets/shaders/144_VideoDecode/Profiles.frag)

分别建立 H.264、H.265、AV1 和 VP9 的 8 位 4:2:0 会话。按编解码类型查队列族、输出格式及参考帧格式。启用内联查询和适用的内联参数，逐项分配并绑定驱动要求的会话内存。

![144_VideoDecode · Windows · NVIDIA GeForce RTX 4080 · `AV1`](../../preview/144_VideoDecode.png)

Windows · NVIDIA GeForce RTX 4080 · `AV1`

## 工作原理

视频会话把编码标准、档次、色度采样、位深、队列族和图像格式组合起来。驱动还可能为每个会话要求独立的内部存储。为四种标准固定相同的分辨率和采样方式，就可以把支持范围、参考图像槽数和内部存储需求分开比较。

**设备准备**　先看视频队列和解码队列扩展，再逐项核对四个标准。VP9 路径另有 `videoDecodeVP9` 功能位，之后还要为指定的档次查找队列族与格式。

按执行顺序阅读　[版本与扩展](Demo.cpp#L11-L26) → [查询和启用特性](Demo.cpp#L29-L74) → [准备资源](Demo.cpp#L76-L112) → [录制命令](Demo.cpp#L175-L204)

## 实现步骤

### 1. 分别构造四种档次

H.264 选择 Main 和逐行图像布局，H.265 与 AV1 选择各自的 Main，VP9 选择 Profile 0。给每次 [CreateDecodeSession](Demo.cpp#L114-L166) 调用传入匹配的能力结构，四个会话都在构建阶段创建。 [Demo.cpp · L76–107](Demo.cpp#L76-L107)

### 2. 选择能解当前格式的队列族

给每个队列族属性挂上视频属性结构，重新查询后按解码操作位筛选。能解 H.264 的族不必然能解其他标准，因此每次打开会话都要用对应操作位查找。 [Video.h · L30–48](../common/modern/Video.h#L30-L48)

### 3. 组合通用与专用参数

通用配置指定 4:2:0 和亮度、色度均为 8 位。解码能力结构后面串接各标准自己的能力结构，再查询最大编码范围、参考图像缓冲区槽数以及标准头文件版本。 [Demo.cpp · L113–130](Demo.cpp#L113-L130)

### 4. 按用途查询两类格式

解码目标保存本帧结果，参考图像缓冲区供后续帧引用。分别使用两种用途查询格式，优先选择双平面 NV12。保存码流长度对齐和输出能否独立于参考图像的信息。 [Demo.cpp · L135–140](Demo.cpp#L135-L140)

```cpp
create.pictureFormat = Format(codec, VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR, item.formats);
create.referencePictureFormat = Format(codec, VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR, referenceCount);
item.picture = create.pictureFormat;
item.reference = create.referencePictureFormat;
item.alignment = caps.minBitstreamBufferSizeAlignment;
item.distinct = (dec.flags & VK_VIDEO_DECODE_CAPABILITY_DPB_AND_OUTPUT_DISTINCT_BIT_KHR) != 0;
```

### 5. 创建有限规模的会话

默认尺寸为 1280×720，允许时只申请一个参考槽和一张活动参考图。启用内联查询，VP9 以外的解码分支还会打开内联会话参数。若内存绑定异常，先销毁刚创建的会话。 [Demo.cpp · L141–165](Demo.cpp#L141-L165)

### 6. 逐项绑定驱动内存

先取需求数量，再逐项读取大小和内存类型掩码。为每项独立分配，将驱动给出的 `memoryBindIndex` 原样写回绑定数组。全部准备好后一次绑定，累加字节数供面板显示。 [Video.h · L79–112](../common/modern/Video.h#L79-L112)

### 7. 读懂测试卡

底部按横向 20 个区段将序号与 `pc.data.z` 比较。这个分量是设备公布的最大 DPB 槽数。画面还包含灰阶、十字和圆环，便于识别图像方向与显示范围。 [Profiles.frag · L21–37](../assets/shaders/144_VideoDecode/Profiles.frag#L21-L37)

```glsl
if (p.y < -.13)
{
    c = vec3(floor(uv.x * 16.) / 16.);
}
if (abs(p.y) < .015 || abs(p.x) < .002)
{
    c = vec3(.94);
}
if (abs(length(p) - .23) < .005)
{
    c = vec3(.04);
}
if (p.y > .29)
{
    c = vec3(.16, .89, .68) * step(1. + floor(uv.x * 20.), pc.data.z);
}
color = vec4(max(q.x, q.y) < 1. ? c : bg, 1.);
```

## 动手验证

在左上角用 `Mode` 切换 `H264`、`H265`、`AV1`、`VP9`。

面板显示最大编码尺寸、参考帧槽数、队列族、格式数量和会话内存。彩条是本例生成的测试图，绿条标记槽数。本例验证会话创建和内存绑定，不读取视频码流。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `H264` | 1280x720 / 2164 KB bound |
| `H265` | 1280x720 / 6540 KB bound |
| `AV1` | 1280x720 / 2260 KB bound |
| `VP9` | 1280x720 / 888 KB bound |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　本机四个会话都请求了 1280×720，H.265 绑定 6540 KB，VP9 绑定 888 KB。比较面板的最大尺寸与申请尺寸，再区分设备的槽数上限和程序实际申请的一个槽。

**排查方法**　`Missing video queue family` 应先核对操作位。`No picture format for this profile` 应区分输出与参考用途。该例在初始化时依次创建全部四个会话，因此其中一个失败也会影响其他档位的展示。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 144_VideoDecode
.\build\examples\Release\144_VideoDecode.exe
python tools/validate_examples.py --only 144 --exercise --frames 7 --capture
```

主要接口为 `KHR_video_decode_queue / inline parameters`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 三角形簇与分区加速结构的内存需求](../143_AccelerationSizes/README.md) · [下一例 · 三种视频编码会话与质量等级](../145_VideoEncode/README.md)
