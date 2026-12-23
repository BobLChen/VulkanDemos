# 155 按实例配置验证层与调试消息

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Pulses.frag](../assets/shaders/155_LayerSettings/Pulses.frag)

向 Khronos 验证层单独枚举它提供的实例扩展。创建第二个 Vulkan 实例并通过 pNext 请求同步验证，再注册只计数本示例信息事件的调试回调。设置只作用于新实例。

![155_LayerSettings · Windows · NVIDIA GeForce RTX 4080 · `One event`](../../preview/155_LayerSettings.png)

Windows · NVIDIA GeForce RTX 4080 · `One event`

## 工作原理

验证层可以为单个 Vulkan 实例接收配置。先向目标层查询它提供的扩展，再通过实例创建链提交选项。调试信使在同一个实例上接收应用主动提交的事件，筛选指定名字后再计数。这样能验证本地消息投递，并且不会改变主窗口实例的设置。

**设备准备**　`dynamicRendering` 用来画出统计结果。学习验证层设置时要继续跟到独立实例的创建信息，查看 `VK_EXT_layer_settings` 如何配置目标层，以及调试信使如何筛选消息。

按执行顺序阅读　[应用版本](Demo.cpp#L11-L18) → [查询和启用特性](Demo.cpp#L21-L37) → [准备资源](Demo.cpp#L49-L121) → [录制命令](Demo.cpp#L123-L163)

## 实现步骤

### 1. 指定扩展的提供者

将 Khronos 验证层名称传给实例扩展枚举函数，先取数量再取列表。查找 `VK_EXT_layer_settings`，缺失时给出明确错误。这里需要的是该层暴露的实例扩展。 [Demo.cpp · L51–66](Demo.cpp#L51-L66)

### 2. 构造有类型的设置项

将 `validate_sync` 写成一个布尔设置，值类型为 `VkBool32`，数量为 1。把设置项连同所属层名称交给设置结构，同时准备设置和调试工具两个扩展名。 [Demo.cpp · L69–74](Demo.cpp#L69-L74)

```cpp
VkBool32 sync = VK_TRUE;
VkLayerSettingEXT option{layer, "validate_sync", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1, &sync};
VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT};
settings.settingCount = 1;
settings.pSettings = &option;
const char* extensions[] = {"VK_EXT_layer_settings", "VK_EXT_debug_utils"};
```

### 3. 只配置第二个实例

让实例创建信息的扩展链指向刚构造的设置。显式启用一个验证层和两个扩展，创建探测实例。原有设备和绘制管线仍属于主实例。 [Demo.cpp · L75–84](Demo.cpp#L75-L84)

### 4. 安装局部调试信使

用探测实例解析创建、销毁和投递入口。信使只接收信息级别的普通消息，将对象指针作为回调上下文。销毁时要先释放信使，再释放探测实例。 [Demo.cpp · L90–110](Demo.cpp#L90-L110)

### 5. 过滤无关消息

先检查消息名称指针，再与 `Lesson155` 精确比较。只有匹配才递增原子计数，避免初始化通知或其他层消息影响当前实验的统计。 [Demo.cpp · L39–47](Demo.cpp#L39-L47)

### 6. 发送并核对回调数

按模式选择 1、4 或 8 条事件。每帧清零，给消息指定统一名称和递增编号，逐条投递到探测实例。实际收到的数量与准备投递的数量不相等就报错。 [Demo.cpp · L125–138](Demo.cpp#L125-L138)

### 7. 从收到的数量绘制圆点

主机将实际计数传入 `pc.data.x`。着色器按圆周等角度放置亮点，每个亮点叠加一圈外环。时间项同时旋转所有点，点数保持不变。 [Pulses.frag · L18–26](../assets/shaders/155_LayerSettings/Pulses.frag#L18-L26)

```glsl
for (int i = 0; i < int(pc.data.x); ++i)
{
    float a = 6.283185 * float(i) / pc.data.x + pc.time * .26;
    vec2 pos = vec2(cos(a), sin(a)) * .275;
    float d = length(p - pos);
    vec3 tag = mix(vec3(.11, .81, .72), vec3(.42, .4, .98), float(i) / 8.);
    c += tag * (1. - smoothstep(.043, .049, d));
    c += tag * .64 * exp(-abs(d - .08) * 460.);
}
```

## 动手验证

在左上角用 `Mode` 切换 `One event`、`Four events`、`Eight events`。

切换发送到本进程回调的事件数量，圆点数量来自实际收到的通知。此例依赖 SDK 中的 Khronos 验证层，普通设备扩展列表不会显示这个层扩展。

| 模式 | Windows 首轮记录 |
| --- | --- |
| `One event` | Local messages 1 / sync requested |
| `Four events` | Local messages 4 / sync requested |
| `Eight events` | Local messages 8 / sync requested |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　四条事件的角间距约为 90°，八条约为 45°。核对界面和日志，再检查代码中 `sync requested` 的来源。它记录提交了设置请求，圆点数量则验证消息链路是否畅通。

**排查方法**　若完全没有收到消息，按实例归属、严重级别、消息类别和名称四项排查。收到八条自定义信息只证明这八次投递成功，不能据此判断某个同步错误一定会被捕获。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 155_LayerSettings
.\build\examples\Release\155_LayerSettings.exe
python tools/validate_examples.py --only 155 --exercise --frames 7 --capture
```

主要接口为 `VK_EXT_layer_settings / debug utils`。此例使用桌面版 Vulkan SDK 构建。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 片段测试、浮点极值与帧边界](../154_FragmentBounds/README.md)
