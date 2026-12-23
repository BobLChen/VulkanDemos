# 105 Vulkan 版本差异与实时能力地图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Atlas.frag](../assets/shaders/105_FeatureAtlas/Atlas.frag)

将两个注册表逐项对比后生成查询代码。启动时分别枚举实例扩展与设备扩展，查询当前头文件能够表达且版本允许的功能结构。支持位表示物理设备报告的能力，不等价于逻辑设备已启用，也不能替代功能运行测试。

![105_FeatureAtlas · Windows · NVIDIA GeForce RTX 4080 · `Reported by driver`](../../preview/105_FeatureAtlas.png)

Windows · NVIDIA GeForce RTX 4080 · `Reported by driver`

<details>
<summary>查看 Android 真机截图</summary>

![105_FeatureAtlas · Android · Adreno 740 · Reported by driver](../../preview/105_FeatureAtlas_Android.png)

Android · Adreno 740 · Reported by driver

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 105 --exercise --frames 7 --logs build/validation/105-frame7
```

</details>

## 工作原理

判断一项功能能否使用，需要分清注册表有无声明、当前实例或设备有没有列出扩展名、是否已有核心版本路径，以及设备是否报告具体的功能位。这里把这几层信息分开采集，再用一张可点选的网格展示。输入同一个扩展名就能比较不同设备。

**设备准备**　先在构造函数中查看 `--api13` 对桌面版的影响。注册表中列出的功能用于逐项查询，设备创建时仅请求本示例运行所需的功能。

按执行顺序阅读　[应用版本](Demo.cpp#L39-L88) → [查询和启用特性](Demo.cpp#L91-L107) → [准备资源](Demo.cpp#L185-L208) → [录制命令](Demo.cpp#L337-L374)

## 实现步骤

### 1. 列出需要比较的条目

先核对两个注册表文件的散列，再分别求出新增名称、旧扩展新增命令以及提升到 Vulkan 1.3 或 1.4 的集合。三个集合可能重叠，合并去重后按名称排序，得到 279 项。编号只在这份快照中稳定。 [vulkan_inventory.py · L67–70](../../tools/vulkan_inventory.py#L67-L70)

```python
added = new.keys() - old.keys()
updated = {k for k in new.keys() & old.keys() if commands(new[k]) - commands(old[k])}
promoted = {k for k in new if new[k].get("promotedto") in ("VK_VERSION_1_3", "VK_VERSION_1_4")}
keys = sorted(added | updated | promoted)
```

### 2. 生成声明与查询代码

将 [中文注释](topics.tsv) 和注册表一一对齐，为每个条目提取命令、功能位和依赖。生成的 [Registry.inc](Registry.inc) 一部分用于静态条目数组，另一部分按编译期头文件支持情况生成具体的查询分支。 [vulkan_inventory.py · L79–108](../../tools/vulkan_inventory.py#L79-L108)

### 3. 选择正确的枚举范围

分别枚举全局实例扩展和当前物理设备扩展，按条目类型选择列表。`listed` 保存修订号，`core` 用应用请求版本和设备版本中较低者判断。一个名字未列出时，仍可能通过已提升的核心路径查询。 [Demo.cpp · L126–158](Demo.cpp#L126-L158)

### 4. 按字段保存结果

用 `VkPhysicalDeviceFeatures2` 串接具体特性结构，逐一访问生成的成员指针。每查一位都增加 `tested`，值为真时再设置掩码并增加 `enabled`。这里统计的是物理设备报告为真的位数。 [Demo.cpp · L110–124](Demo.cpp#L110-L124)

```cpp
void Read(State& state, VkStructureType type, std::initializer_list<VkBool32 T::*> fields)
{
    T flags{type};
    VkPhysicalDeviceFeatures2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &flags};
    MODERN_INSTANCE(vkGetPhysicalDeviceFeatures2)(m_Gpu, &info);
    for (auto field : fields)
    {
        if (flags.*field)
        {
            state.mask |= uint64_t(1) << state.tested;
            ++state.enabled;
        }
        ++state.tested;
    }
}
```

### 5. 把结果交给 GPU

每个单元写入四个整数，依次为类别、查询位数、支持位数和是否符合筛选条件。传入选中编号和行列数后，只需一个全屏绘制便可显示整张表。 [Demo.cpp · L337–350](Demo.cpp#L337-L350)

### 6. 读取格子与进度条

用行号和列号恢复线性索引，在读取缓冲之前排除越界位置。紫色优先标出已达核心版本的条目，青色表示按名枚举，条形长度取支持位数与查询位数之比。没有查询数据时不画条形。 [Atlas.frag · L22–45](../assets/shaders/105_FeatureAtlas/Atlas.frag#L22-L45)

### 7. 由概览进入单项

展开依赖，逐个查看命令和功能位。测试日志中的 `CAP` 依次给出编号、修订号、核心标志、查询位数和位掩码。例如，查询三位时若掩码是 5，则第 1、3 位为真，第 2 位为假。 [Demo.cpp · L279–328](Demo.cpp#L279-L328)

## 动手验证

在左上角用 `Mode` 切换 `All entries`、`Core promotions`、`Reported by driver`、`Not listed`。

从对照表复制编号，在 Entry 中定位，或者搜索扩展名、点击方格。紫色为当前 API 已提升的条目，青色为显式枚举，灰色为未列出。条形表示功能位数量占比，Amount 切换具体名称。用 Command 逐个查看接口名，展开 Registry dependencies 查看注册表依赖表达式。加号表示同时满足，逗号表示任选其一。Windows 默认使用 1.4，可传入 `--api13` 切到 1.3。

| 模式 | Windows 首轮记录 | Android 首轮记录 |
| --- | --- | --- |
| `All entries` | 170 listed / 143 feature queries | 36 listed / 29 feature queries |
| `Core promotions` | 170 listed / 143 feature queries | 36 listed / 29 feature queries |
| `Reported by driver` | 170 listed / 143 feature queries | 36 listed / 29 feature queries |
| `Not listed` | 170 listed / 143 feature queries | 36 listed / 29 feature queries |

表格取自首轮各模式的日志，截图取自测试末帧。自动切换时，面板统计文字可能滞后一帧，核对数值请看对应行的记录。

**对照实验**　先搜索 `VK_KHR_dynamic_rendering`，记录核心版本与功能位。再搜索 `VK_EXT_mesh_shader`，分别看 taskShader 与 meshShader。最后在离线页切换版本并取消一个依赖，观察条件改变时原始设备报告是否保持不变。

**排查方法**　`tested` 为零可能表示当前头文件缺少结构，也可能该条目没有可查询的布尔位。来自单独验证层的扩展还要按层名再次枚举，参见 [155 号](../155_LayerSettings/README.md)。实际运行仍应检查格式、队列与所需功能位。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 105_FeatureAtlas
.\build\examples\Release\105_FeatureAtlas.exe --entry=VK_EXT_mesh_shader
.\build\examples\Release\105_FeatureAtlas.exe --api13 --vendor=0x1002 --entry=VK_AMD_shader_early_and_late_fragment_tests
python tools/validate_examples.py --only 105 --exercise --frames 7 --capture
```

## 离线逐项实验

使用与 [特性对照](../../document/VULKAN_FEATURES.md) 相同的两份注册表。指定一个新 HTML 路径，脚本将 279 项依赖表达式解析为可勾选的条件，同时列出命令、特性位、结构和枚举。可重复传入 `--log` 加载多台设备的 105 号日志，也可以不传日志，手动指定版本与已列出的扩展。

```powershell
python tools/validate_examples.py --only 105 --frames 7 --exercise --capture --logs build/atlas
python tools/vulkan_inventory.py baseline.xml registry.xml --check --html build/atlas.html --log build/atlas/105_FeatureAtlas.log
```

选择一个条目，切换核心版本，取消其中一个扩展依赖，观察替代路径是否仍满足。只计算该条目的直接依赖，表外名称默认关闭。勾选不会更改实测结果或在驱动中启用扩展。单个条目可以通过 HTML 页的片段标识符定位，例如 `#VK_EXT_mesh_shader`。

主要接口为 `Vulkan 1.2.176 to 1.4.372`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 队列优先级查询与校准时间戳](../104_QueueTiming/README.md) · [下一例 · 深度裁剪空间和独立钳制](../106_ClipVolumes/README.md)
