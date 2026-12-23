# 105 Vulkan 版本差异与实时能力地图

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Atlas.frag](../assets/shaders/105_FeatureAtlas/Atlas.frag)

将两个注册表逐项对比后生成查询代码。启动时分别枚举实例扩展与设备扩展，查询当前头文件能够表达且版本允许的功能结构。支持位表示物理设备报告的能力，不等价于逻辑设备已启用，也不能替代功能运行测试。

## 运行与观察

从对照表复制编号，在 Entry 中定位，或者搜索扩展名、点击方格。紫色为当前 API 已提升的条目，青色为显式枚举，灰色为未列出。条形表示功能位数量占比，Amount 切换具体名称。用 Command 逐个查看接口名，展开 Registry dependencies 查看注册表依赖表达式。加号表示同时满足，逗号表示任选其一。Windows 默认使用 1.4，可传入 `--api13` 切到 1.3。

模式包括 `All entries`、`Core promotions`、`Reported by driver`、`Not listed`。点击窗口左上方的 `Mode` 切换，`Animate` 控制动画。

```powershell
cmake --build build --config Release --target 105_FeatureAtlas
.\build\examples\Release\105_FeatureAtlas.exe --entry=VK_EXT_mesh_shader
.\build\examples\Release\105_FeatureAtlas.exe --api13 --vendor=0x1002 --entry=VK_AMD_shader_early_and_late_fragment_tests
python tools/validate_examples.py --only 105 --exercise --capture
```

## 离线逐项实验

使用与 [特性对照](../../document/VULKAN_FEATURES.md) 相同的两份注册表。指定一个新 HTML 路径，脚本将 279 项依赖表达式解析为可勾选的条件，同时列出命令、特性位、结构和枚举。可重复传入 `--log` 加载多台设备的 105 号日志，也可以不传日志，手动指定版本与已列出的扩展。

```powershell
python tools/validate_examples.py --only 105 --frames 7 --exercise --capture --logs build/atlas
python tools/vulkan_inventory.py baseline.xml registry.xml --check --html build/atlas.html --log build/atlas/105_FeatureAtlas.log
```

选择一个条目，切换核心版本，取消其中一个扩展依赖，观察替代路径是否仍满足。只计算该条目的直接依赖，表外名称默认关闭。勾选不会更改实测结果或在驱动中启用扩展。单个条目可以通过 HTML 页的片段标识符定位，例如 `#VK_EXT_mesh_shader`。

主要接口为 `Vulkan 1.2.176 to 1.4.372`。Android 版通过设备能力检查后可从目录启动。
