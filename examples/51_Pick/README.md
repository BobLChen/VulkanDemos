# 51 鼠标射线拾取

[全部示例](../README.md) · [上一例](../50_PNTessellation/README.md) · [下一例](../52_HDRPipeline/README.md)

把屏幕指针转换成世界空间射线，找出它与场景三角形的交点。

## 运行与观察

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 51_Pick
.\build\examples\Release\51_Pick.exe
```

把指针从空白区域移到桥面和角色身上，观察红色标记随可拾取表面变化。

## 代码导读

在 [PickDemo.cpp](PickDemo.cpp) 中查看 `UpdateLine` 和 `IntersectTriangle`。先将窗口坐标映射到裁剪空间，再用相机逆变换还原射线。逐个测试三角形并利用命中距离选择表面，更新红色线段。

窗口坐标的纵轴与投影空间方向相反。只应接受位于射线前方的有效命中。

## 关联文件

- [着色器 51_Pick](../assets/shaders/51_Pick/)
- [Line.vert](../assets/shaders/51_Pick/Line.vert)、[Solid.vert](../assets/shaders/51_Pick/Solid.vert)、[Line.frag](../assets/shaders/51_Pick/Line.frag)、[Solid.frag](../assets/shaders/51_Pick/Solid.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 51 --frames 12 --capture
```

检查 `build/validation/51_Pick.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。
