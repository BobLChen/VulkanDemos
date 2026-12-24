# Android 构建与真机校验

在 Android Studio 中打开仓库的 [Android](../Android) 目录，选择 `app`，连接真机并运行。应用内可以按编号、中文主题或工程名查找 96 个示例，包括 [原有 72 个](../examples/README.md) 和 [新增 24 个](../examples/common/modern/README.md)。点击条目后进入横屏，按系统返回键回到列表。

## 环境

| 组件 | 工程设置 |
| --- | --- |
| 构建工具 | JDK 17、Gradle Wrapper 8.11.1、Android Gradle Plugin 8.10.0 |
| Android SDK | Platform 35、Build Tools 35.0.0、Platform Tools |
| 原生工具 | NDK 27.1.12297006、CMake 3.22.1 |
| 运行设备 | arm64-v8a、Android 9 / API 28 或更高版本、Vulkan 1.1 或更高版本 |

在 SDK Manager 安装对应组件。命令行构建时将 `JAVA_HOME` 指向 JDK 17，把 `ANDROID_HOME` 指向 SDK 目录，并将 `platform-tools` 加入 `PATH`。Android Studio 也支持在 `Android/local.properties` 指定 `sdk.dir`。

从仓库根目录执行以下命令。macOS 和 Linux 使用 `./gradlew`。

```powershell
cd Android
.\gradlew.bat :app:assembleDebug
adb devices -l
adb install -r -t .\app\build\outputs\apk\debug\app-debug.apk
adb shell am start -n org.boblchen.vulkandemos/.MainActivity
```

首次构建 Debug 时，[validation.gradle](../Android/app/validation.gradle) 下载 [Khronos Android 验证层 1.4.370.0](https://github.com/KhronosGroup/Vulkan-ValidationLayers/releases/tag/vulkan-sdk-1.4.370.0) 并校验 SHA-256。离线环境可以预先将 `android-binaries-1.4.370.0.zip` 放到 `Android/.gradle/vvl/`，并准备好 Gradle 发行包、插件和 SDK 依赖，构建时加 `--offline`。

`:app:assembleRelease` 输出 `app/build/outputs/apk/release/app-release-unsigned.apk`。Release 不携带验证层，发布前需要签名。Debug 使用应用私有目录记录验证结果，无需修改设备全局设置。参见 [Android Vulkan 验证层说明](https://developer.android.com/ndk/guides/graphics/validation-layer)。

## 运行与能力差异

- 73 号起的公共依赖为 Vulkan 1.3、`synchronization2` 和 `maintenance4`。各示例分别请求所需的扩展与功能位，例如 73 号还会启用 `dynamicRendering`。目录收录 73–78、81、87、88、90–94、97、100、103、105–109、149、150。编号与 Windows 工程一致。
- [105 号](../examples/105_FeatureAtlas/README.md) 可搜索或点选 279 个扩展，显示手机驱动的枚举结果。功能位查询受 NDK 头文件限制。97 号演示 ASTC HDR，109 号使用 QCOM 图像处理和图块属性，150 号移动片元密度图的高精度区域。
- 单指拖动和双指捏合分别映射到鼠标拖动及滚轮。具体操作取决于示例的相机和 ImGui 控件。
- 应用启动时探测 GPU 的多视图、几何、细分、管线统计、子组和光线查询功能。缺少对应能力的条目会置灰。不同驱动支持的格式、采样数和扩展组合可能有差异。
- 横屏场景按屏幕长宽比渲染，长边最多 1600 像素。最后一遍渲染按 [Android 表面预旋转](https://developer.android.com/games/optimize/vulkan-prerotation) 写入交换链。截图在预旋转前回读，保持横向。
- 对不支持线性采样的深度和浮点格式使用最近点过滤。46 号几何着色器只输出三角形，省去可选的几何点大小能力。

| 编号 | 安卓实现 |
| --- | --- |
| 44 | 计算着色器追踪原场景的反射和折射光线。CPU 构建 BVH，GPU 无栈遍历，计算目标为 512 × 256。 |
| 61 | 沿用 CPU 光追和纹理展示。 |
| 62–63 | 使用 `VK_KHR_ray_query` 和 `VK_KHR_acceleration_structure` 查询三角形重心坐标或原始 glTF 室内场景的交点。 |
| 64–65 | 随机采样、多次反弹、粗糙度与反射。为限制手机单帧负载，采样数上限为 4，反弹上限为 8。 |
| 66 | 安卓在计算着色器内按实例选择折射、漫反射、Lambert 和金属材质。桌面版使用 NV 命中组和着色器绑定表。 |
| 67–68 | 分别加载 `boy.glb` 和 `diorama.glb`，渐进累积采样。相机或参数变化时清空历史权重。68 号另做光源可见性查询。 |
| 71 | 使用标准子组操作展示调用编号、奇偶、分组和首个活跃调用。NVIDIA Warp/SM 编号仅在桌面版展示。 |

## 真机验证

重新安装后，先确认手机上运行的 APK 与本次构建一致。系统显示的版本名可能相同。下面的 PowerShell 命令适用于本工程打出的单个调试 APK，在 `Android` 目录、只连接一台设备时执行。若手机弹出安装确认，请先在手机上完成确认。

```powershell
$apk = '.\app\build\outputs\apk\debug\app-debug.apk'
$localHash = (Get-FileHash -LiteralPath $apk -Algorithm SHA256 -ErrorAction Stop).Hash
$paths = @(adb shell pm path org.boblchen.vulkandemos)
if ($LASTEXITCODE -ne 0 -or $paths.Count -ne 1 -or $paths[0] -notmatch '^package:/data/app/[\w.~=/+-]+/base\.apk$') {
    throw '请检查手机连接与单个调试 APK 的安装状态'
}
$remoteApk = $paths[0] -replace '^package:', ''
$remoteHash = ((adb shell sha256sum $remoteApk) -split '\s+')[0]
if ($LASTEXITCODE -ne 0 -or $remoteHash -ne $localHash) { throw '请核对手机上的 APK 和本地构建' }
Write-Output "APK SHA-256  $remoteHash"
```

安装 Debug 后，在 `Android` 目录使用 Python 3.9 或以上版本运行 [tools/validate.py](../Android/tools/validate.py)。脚本启动前会停止本应用正在运行的示例。若连接了多台设备，在命令末尾加 `--serial <设备序列号>`。

```powershell
python tools/validate.py --frames 12 --logs build/validation/default
python tools/validate.py --exercise --frames 36 --logs build/validation/options
python tools/validate.py --only 73 74 105 109 149 150 --exercise --frames 7 --logs build/validation/modern
python tools/validate.py --cold --only 1 2 44 62 71 --logs build/validation/cold
```

默认连续切换示例，结果中保留渲染进程 PID 便于排查生命周期问题。`--cold` 在每例之前停止应用。`--exercise` 对支持自动切换的控件逐项切换，检查每个选项的覆盖记录。一次测试产生 `results.json`、逐例日志和末帧 PNG。失败时脚本返回非零退出码。

通过要求包括对应的运行标记、规定的成功呈现帧数、Khronos 验证层与同步校验开启、零验证告警和错误、可回读且包含颜色变化的图像。62–68 号还检查加速结构构建记录。73 号起额外检查叠加面板前的场景像素和示例结果。截图可辅助人工检查场景、着色和布局。

要复现 96 例的分组检查，可以用 PowerShell 从 APK 对应的目录清单取出所有新增编号。前 72 例各呈现 12 帧，新增 24 例各呈现 7 帧并轮换模式。总计 1,032 帧。校验通过后还要查看截图，尤其留意宽屏边角是否露出清屏色，例如 [59 号的天空](../examples/59_MotionBlur/README.md)。

```powershell
$ids = Get-Content -LiteralPath app/src/main/assets/samples.tsv -Encoding utf8 |
    ForEach-Object { [int](($_ -split '_')[0]) }
$modern = $ids | Where-Object { $_ -gt 72 }
python tools/validate.py --only (1..72) --frames 12 --logs build/validation/classic
python tools/validate.py --only $modern --exercise --frames 7 --logs build/validation/modern
```

## 工程结构

- [app/src/main/assets/samples.tsv](../Android/app/src/main/assets/samples.tsv) 是目录与原生工厂注册表的共同数据源。每行由 `编号_示例目录名`、一个制表符和中文标题组成。
- [app/CMakeLists.txt](../Android/app/CMakeLists.txt) 引用 `examples` 中的源码，给入口工厂和重名类型分配独立名称，统一打包进 `libvulkan_demos.so`。安卓光线查询实现位于 [app/src/main/cpp](../Android/app/src/main/cpp)。
- [app/build.gradle](../Android/app/build.gradle) 同步共用模型、纹理、字体及预编译的 SPIR-V。安卓专用 GLSL 放在 [app/src/main/shaders](../Android/app/src/main/shaders)，由 NDK 编译。替换同名着色器时要从同步规则排除旧的 `.spv`。
- [LaunchAndroid.cpp](../Engine/Monkey/Launch/LaunchAndroid.cpp) 负责原生窗口、输入、暂停和恢复。应用目录与渲染器运行在独立进程中。安卓的构建入口、预旋转和光线查询不加入 Windows 构建。
