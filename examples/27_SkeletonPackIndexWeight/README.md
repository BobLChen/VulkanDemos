# 27 打包骨骼索引和权重

[全部示例](../README.md) · [上一例](../26_SkeletonMatrix4x4/README.md) · [下一例](../28_SkeletonQuat/README.md)

降低顶点携带蒙皮信息的开销，观察打包前后同一动画的差异。

![27 · 打包骨骼索引和权重 · Windows](../../preview/27_SkeletonPackIndexWeight.png)

Windows · NVIDIA GeForce RTX 4080

<details>
<summary>查看 Android 真机截图 · Adreno 740</summary>

![27 · 打包骨骼索引和权重 · Android](../../preview/27_SkeletonPackIndexWeight_Android.png)

</details>

## 工作原理

本例保持 26 号的矩阵混合算法，只改变顶点传输格式。原来的四个浮点索引和四个浮点权重共 32 字节，压缩成三个 32 位整数后占 12 字节。节约的是每顶点蒙皮属性，矩阵块大小没有随之缩小。

## 实现步骤

### 1. 请求打包属性

用 `VA_SkinPack` 代替两个独立属性。顶点程序用 `uvec3` 接收原始数据，需要保持整数输入类型，否则着色器无法按位还原。 [SkeletonPackIndexWeightDemo.cpp · L199–209](SkeletonPackIndexWeightDemo.cpp#L199-L209)

### 2. 在载入端装箱

四个编号各用 8 位，依次放入第一个整数的高位到低位。把权重乘 65535 并四舍五入，每两个 16 位权重打包到一个整数。用字节复制保留位型。 [DVKModel.cpp · L369–381](../../Engine/Monkey/Demo/DVKModel.cpp#L369-L381)

### 3. 拆出骨骼编号

右移 24、16、8、0 位后分别与 `0xFF` 做按位与。操作顺序与写入端一致，每个编号的可表示范围为 0 到 255，实际使用仍受骨骼表容量限制。 [obj.vert · L31–38](../assets/shaders/27_SkeletonPackIndexWeight/obj.vert#L31-L38)

```glsl
ivec4 UnPackUInt32To4Byte(uint packIndex)
{
    uint idx0 = (packIndex >> 24) & 0xFF;
    uint idx1 = (packIndex >> 16) & 0xFF;
    uint idx2 = (packIndex >> 8)  & 0xFF;
    uint idx3 = (packIndex >> 0)  & 0xFF;
    return ivec4(idx0, idx1, idx2, idx3);
}
```

### 4. 重新归一化

将后两个整数各拆成两项，按原顺序组成四个权重。量化取整后总和可能与 65535 有偏差，按真实总和归一化，并用 1 作为除数下限。 [obj.vert · L49–53](../assets/shaders/27_SkeletonPackIndexWeight/obj.vert#L49-L53)

```glsl
ivec4 skinIndex   = UnPackUInt32To4Byte(inSkinPack.x);
ivec2 skinWeight0 = UnPackUInt32To2Short(inSkinPack.y);
ivec2 skinWeight1 = UnPackUInt32To2Short(inSkinPack.z);
vec4 skinWeight = vec4(skinWeight0, skinWeight1);
skinWeight /= max(dot(skinWeight, vec4(1.0)), 1.0);
```

### 5. 复用矩阵路径

使用解出的局部索引访问骨骼调色板。加权矩阵、模型变换、法线变换都可和上一例逐行比较，因此容易定位压缩带来的差异。 [obj.vert · L55–69](../assets/shaders/27_SkeletonPackIndexWeight/obj.vert#L55-L69)

## 动手验证

关闭 AutoPlay，停在和 26 号相同的时间，观察关节边缘及快速变化的骨骼。

**对照实验**　把编号 1、2、3、4 依次装入，得到 `0x01020304`。再把两个相同的 0.5 量化，各得 32768。除以两者之和 65536 后仍为 0.5。

**排查方法**　角色四肢互换时先检查最高字节对应哪个骨骼。若所有编号都接近零，检查顶点属性是否被解释成了归一化浮点向量。

## 构建与运行

按 [Windows 构建说明](../../document/BUILD_Windows.md) 配置后，在仓库根目录执行以下命令。

```powershell
cmake --build build --config Release --target 27_SkeletonPackIndexWeight
.\build\examples\Release\27_SkeletonPackIndexWeight.exe
```

按 [Android 构建说明](../../document/BUILD_Android.md) 安装调试版后，在仓库根目录运行真机验证。

```powershell
python Android/tools/validate.py --only 27 --frames 12
```

## 关联文件

- [主程序](SkeletonPackIndexWeightDemo.cpp)
- [骨骼权重与顶点打包](../../Engine/Monkey/Demo/DVKModel.cpp)
- [着色器 27_SkeletonPackIndexWeight](../assets/shaders/27_SkeletonPackIndexWeight/)
- [obj.vert](../assets/shaders/27_SkeletonPackIndexWeight/obj.vert)、[obj.frag](../assets/shaders/27_SkeletonPackIndexWeight/obj.frag)

## 单例验证

```powershell
python tools/validate_examples.py --only 27 --frames 12 --capture
```

检查 `build/validation/27_SkeletonPackIndexWeight.log` 与同名 PNG。校验层应处于启用状态，进程退出码为 0，成功呈现 12 帧且没有校验错误或警告。

自动测试覆盖 `Anim`（0）、`AutoPlay`（0、1）。以下命令将取值记录到 `build/validation/options/results.json`。

```powershell
python tools/validate_examples.py --only 27 --exercise --frames 36 --logs build/validation/options
```
