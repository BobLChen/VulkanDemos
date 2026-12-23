# Windows x64 构建与验证

[示例索引](../examples/README.md) · [项目首页](../README.md)

[现代 Vulkan 项目](../examples/common/modern/README.md) 合计 83 个，原有项目 72 个。使用 SDK 1.4.370 或更新的头文件编译现代项目。CMake 将其分组为 `examples/Modern Vulkan`，并为它们启用 C++17。旧头文件会跳过这组目标，配置时加 `-DVULKAN_MODERN=OFF` 也可主动关闭。运行现代项目需要 Vulkan 1.3 或 1.4 及对应功能，部分依赖指定厂商的设备。

## 准备环境

- 安装带有 C++ 桌面开发工作负载和 Windows SDK 的 Visual Studio 2022。
- 项目声明的 CMake 最低版本为 3.14。使用 Visual Studio 2022 生成器时应安装支持该生成器的版本。本流程在 CMake 4.0.2 下验证。
- 安装 [Vulkan SDK](https://www.lunarg.com/vulkan-sdk/)，包括 Khronos 校验层、`glslangValidator` 和 `spirv-val`。使用支持所选示例的 GPU 和驱动。
- 批量测试使用 Python 3 标准库，以下命令在 Python 3.11 下验证。

在 PowerShell 中检查工具。若 `VULKAN_SDK` 指向已经卸载的版本，可以在本终端设置实际安装目录。下面以 1.4.370.0 为例。

```powershell
$env:VULKAN_SDK = 'C:\VulkanSDK\1.4.370.0'
$env:Path = "$env:VULKAN_SDK\Bin;$env:Path"
Get-Command cmake, git, python, glslangValidator, spirv-val, vulkaninfo
vulkaninfo --summary
```

## 生成和运行

已克隆工程时直接进入仓库根目录。首次获取代码可以执行下面两行。

```powershell
git clone https://github.com/BobLChen/VulkanDemos.git
cd VulkanDemos
```

配置和编译全部目标。生成目录和源目录分开，所有命令均从仓库根目录运行。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -T host=x64
cmake --build build --config Release --parallel 12
.\build\examples\Release\2_Triangle.exe
```

也可以只构建一个示例，或用 `cmake --open build` 在 Visual Studio 中打开解决方案并把示例设置为启动项目。

```powershell
cmake --build build --config Release --target 31_MSAA
cmake --build build --config Release --parallel 8 --target modern_demos
.\build\examples\Release\31_MSAA.exe --frames=120
```

模型、纹理和字体从 [examples/assets](../examples/assets/) 读取。移动仓库后需要按新路径重新配置构建目录。降低 `--parallel` 的值可减少并行编译的内存需求。

## 着色器

[编译脚本](../tools/compile_shaders.py) 按实际着色器目录编号选择文件。默认重编所有阶段，1–72 号使用 Vulkan 1.1，73 号起使用 Vulkan 1.3。部分示例还需要 `spirv-as` 或 `spirv-dis`。脚本逐个调用 `spirv-val`。输出写入 `build/shader-audit`。只有显式传入 `--write` 才会把通过检查的结果写回源码旁边的 `.spv`。原有着色器目录中的 `compile.py` 使用写回模式。

```powershell
python tools/compile_shaders.py
python tools/compile_shaders.py --only 22 27
```

3 至 6、8 号共享 2 号着色器，23 号共享 22 号。1 号使用内嵌的 ImGui 着色器。现代示例也共用着色器，例如 73 号的全屏顶点着色器。运行 `--rebuilt` 前先编译测试所需的全部目录。

## 验证运行结果

[批量脚本](../tools/validate_examples.py) 从示例目录枚举程序，默认使用 `build/examples/Release` 下的可执行文件。每次启动独立进程，实际创建交换链并呈现。默认隐藏窗口，添加 `--visible` 可观察运行过程。

```powershell
python tools/validate_examples.py --only 2 7 31 --frames 12 --capture
python tools/validate_examples.py --frames 24 --capture --logs build/validation/default
python tools/compile_shaders.py
python tools/validate_examples.py --only (1..72) --frames 12 --gpu-assisted --rebuilt --capture --logs build/validation/gpu
python tools/validate_examples.py --only (73..155) --exercise --frames 7 --rebuilt --capture --logs build/validation/modern
python tools/validate_examples.py --predecessor --exercise --frames 7 --rebuilt --capture --logs build/validation/earlier
python tools/validate_examples.py --exercise --frames 36 --logs build/validation/options
```

- 上述批量命令会检查所有选中项。缺少二进制、扩展或所需设备时记录失败。只编译旧项目时加 `--only (1..72)`，测试现代项目时可按实际设备缩小编号范围。`--predecessor` 只检查 102、111、142 号的早期接口。
- 常规测试使用校验层和同步校验，启用对着色器访问的检查。每例必须成功启用 `VK_LAYER_KHRONOS_validation`、呈现指定帧数、正常退出且日志没有 Vulkan 报错或警告。
- `--gpu-assisted` 需要支持对应特性的 Vulkan 1.2 设备。脚本只在使用对应阶段的示例中请求 EXT 网格着色和 KHR 光追命令检查。部分 GPU 辅助检查会受着色器二进制、描述符预留等限制，和常规同步验证分开记录。62 至 68 号使用 NV 光追接口。
- `--exercise` 按帧修改已接入的界面选项，可与 `--only 22 31 72` 等参数组合。大范围滑块使用代表值。`results.json` 的 `controls` 字段列出实际选中的值。帧数不足以走完计划中的取值时，脚本会报告失败。该模式不模拟系统鼠标和键盘。
- 现代示例在界面绘制前检查场景像素，记录每次检查的模式和像素统计，并执行示例自己的结果检查。
- `--capture` 回读最后一帧，检查尺寸、文件和像素变化。渲染是否符合预期仍需参考每个示例的观察步骤。脚本只验证实际经过的运行路径。
- 默认结果位于 `build/validation`。`results.json` 记录退出码、设备、实际呈现帧数及校验消息。同名 `.log` 保留完整输出，启用截图时还会生成 `.png`。可以用 `--bin` 指定其他配置的二进制目录，用 `--logs` 分开保存不同轮次。

## 排查环境问题

- 若 CMake 找不到 Vulkan 库，检查 `VULKAN_SDK` 和 `build/CMakeCache.txt` 中的 `Vulkan_INCLUDE_DIR`、`Vulkan_LIBRARY` 是否属于当前 SDK。
- 62 至 68 号需要 `VK_NV_ray_tracing`，63 至 68 号还使用描述符索引。71 号需要 `VK_NV_shader_sm_builtins` 等特性。缺少必需扩展时查看对应日志中的设备选择信息。
- 若 `vulkaninfo --summary` 和所有示例都报告相同的缺失隐式层 JSON，检查卸载工具遗留的注册项。可使用原工具的安装程序修复。临时排查时，下面的脚本只在本终端为后续进程指定已启用且文件仍存在的隐式层清单。它不会修改注册表。请先确认显示的路径属于可信软件，测试结束后关闭该终端。

```powershell
$keys = 'HKLM:\SOFTWARE\Khronos\Vulkan\ImplicitLayers', 'HKCU:\SOFTWARE\Khronos\Vulkan\ImplicitLayers'
$manifests = foreach ($path in $keys) {
    if (Test-Path -LiteralPath $path) {
        $key = Get-Item -LiteralPath $path
        $key.Property | Where-Object {
            $key.GetValue($_) -eq 0 -and (Test-Path -LiteralPath $_ -PathType Leaf)
        }
    }
}
$manifests
if ($manifests) { $env:VK_IMPLICIT_LAYER_PATH = $manifests -join ';' }
```

有关隐式层搜索路径的说明见 [Vulkan Loader 文档](https://github.com/KhronosGroup/Vulkan-Loader/blob/main/docs/LoaderLayerInterface.md#layer-discovery)。
