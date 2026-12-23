# 9 从 OBJ 载入网格

[全部示例](../README.md) · [上一例](../8_OptimizeVertexIndexBuffer/README.md) · [下一例](../10_Pipelines/README.md)

用 Suzanne 猴头替换手写三角形，观察网格、节点和法线各自的作用。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 9_LoadMesh
.\build\examples\Release\9_LoadMesh.exe
```

开启 AutoRotate，观察耳朵和鼻尖上的明暗，检查模型是否绕自身转动。

## 代码导读

在 [9_LoadMesh.cpp](9_LoadMesh.cpp) 中查看 `LoadAssets` 和 `SetupCommandBuffers`。加载 suzanne.obj 后，按顶点属性构建缓冲并从场景节点取得模型变换。光照明暗让曲面轮廓可见。

模型文件的顶点布局应与着色器输入一致。若光照方向异常，先检查法线是否随模型变换。

## 关联文件

- [着色器 9_LoadMesh](../assets/shaders/9_LoadMesh/)
- [mesh.vert](../assets/shaders/9_LoadMesh/mesh.vert)、[mesh.frag](../assets/shaders/9_LoadMesh/mesh.frag)
- [模型导入](../../Engine/Monkey/Demo/DVKModel.cpp)

## 单例验证

```powershell
python tools/validate_examples.py --only 9 --frames 12 --capture
```

检查 `build/validation/9_LoadMesh.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `AutoRotate`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 9 --exercise --frames 36 --logs build/validation/options
```
