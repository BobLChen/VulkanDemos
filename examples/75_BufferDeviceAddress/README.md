# 75 按设备地址遍历 GPU 粒子链

[现代 Vulkan 示例](../common/modern/README.md) · [C++ 实现](Demo.cpp) · [Trail.vert](../assets/shaders/75_BufferDeviceAddress/Trail.vert) · [Glow.frag](../assets/shaders/75_BufferDeviceAddress/Glow.frag)

把一条粒子链交错存放在两个独立 VkBuffer 中。顶点着色器从推送常量接收首节点的真实设备地址，通过 buffer_reference 在分配之间跳转，标量布局下节点占 24 字节。

![75_BufferDeviceAddress · Windows · NVIDIA GeForce RTX 4080 · `Archipelago`](../../preview/75_BufferDeviceAddress.png)

Windows · NVIDIA GeForce RTX 4080 · `Archipelago`

<details>
<summary>查看 Android 真机截图</summary>

![75_BufferDeviceAddress · Android · Adreno 740 · Archipelago](../../preview/75_BufferDeviceAddress_Android.png)

Android · Adreno 740 · Archipelago

按 [Android 指南](../../document/BUILD_Android.md) 安装调试版后，在 `Android` 目录执行。脚本会停止本应用正在运行的示例，将截图和日志保存在指定目录。

```powershell
python tools/validate.py --only 75 --exercise --frames 7 --logs build/validation/75-frame7
```

</details>

## 工作原理

链表的下一个节点可以位于另一块分配中。CPU 先把设备地址写入节点，顶点着色器再从链头出发沿地址取数据。实例号在这里表示要前进的次数。这样可以示范跨缓冲区的间接寻址，也能看出逐节点遍历的代价为何随链长增加。

## 实现步骤

### 1. 先对齐两端的内存布局

三个颜色浮点数占 12 字节，相位再占 4 字节，末尾是 8 字节的 `VkDeviceAddress`。用 `static_assert` 固定总长为 24，并在着色器端选择标量布局和 8 字节地址对齐。 [Demo.cpp · L12–23](Demo.cpp#L12-L23)

### 2. 获取两块存储的基址

48 个节点均分到两个缓冲，创建时包含设备地址用途。`vkGetBufferDeviceAddress` 返回供 GPU 使用的基址，CPU 通过映射指针填写数据。两种地址承担的角色不同。 [Demo.cpp · L32–43](Demo.cpp#L32-L43)

### 3. 把奇偶节点串成环

节点 `i` 存在第 `i % 2` 块缓冲的第 `i / 2` 个位置。写 `next` 时先切到另一块，再加上下一个节点在该块中的字节偏移。第 47 项绕回第 0 项，因此最后一个指针也有效。 [Demo.cpp · L44–53](Demo.cpp#L44-L53)

```cpp
for (uint32 i = 0; i < count; ++i) {
    auto& node = static_cast<Node*>(buffers[i % 2]->mapped)[i / 2];
    const float t = float(i) / count;
    node.shade[0] = 0.15f + t * 0.85f;
    node.shade[1] = 0.90f - t * 0.55f;
    node.shade[2] = 1.00f - t * 0.84f;
    node.phase = t;
    node.next = addresses[(i + 1) % 2] + ((i + 1) % count / 2) * sizeof(Node);
}
head = addresses[0];
```

### 4. 按位传递链头

`memcpy` 将地址的位模式保存在推送常量里。若先把地址数值转成浮点数，就有丢失低位的风险。每个可见节点画六个顶点，构成一张面向屏幕的小方片。 [Demo.cpp · L60–67](Demo.cpp#L60-L67)

### 5. 在顶点阶段解引用

实例 0 直接使用链头，实例 2 先访问第一块的第 0 项，再跳到第二块的第 0 项，最后回到第一块的第 1 项。取出相位后按不同的三角函数组织群岛、双星或螺旋。 [Trail.vert · L15–21](../assets/shaders/75_BufferDeviceAddress/Trail.vert#L15-L21)

```glsl
Node cursor = pc.head;
for (int i=0; i<gl_InstanceIndex; ++i) cursor = cursor.next;
float f = cursor.phase;
float a = f*6.2831853 + pc.t*.36;
vec2 pos = vec2(.68,.36) * vec2(cos(a),sin(a)) * (.76+.24*cos(7.*a+pc.t));
if (pc.mode==1) pos=vec2(.43*cos(a),.27*sin(a)) + vec2(.19*cos(9.*a),.13*sin(9.*a));
if (pc.mode==2) pos=vec2((f-.5)*1.32,.31*sin(a*2.+pc.t));
```

### 6. 把方片变成球形光点

圆外片元被丢弃，圆内用半球方程补齐法线的 z 分量。用节点颜色、方向光和高光共同生成立体感，几何本身仍是两枚三角形。 [Glow.frag · L7–11](../assets/shaders/75_BufferDeviceAddress/Glow.frag#L7-L11)

## 动手验证

在左上角用 `Mode` 切换 `Archipelago`、`Binary stars`、`Helix`。

改变 Amount 观察链上的粒子逐个显现。每个实例从头遍历到自己的节点，颜色渐变能帮助发现步长或链接次序错误。演示刻意采用短链，避免把线性查找用在大规模粒子系统。

本次 Windows 验证记录为 `34 linked nodes / 2 buffers`。

**对照实验**　暂停动画并选择螺旋。将 `Amount` 从 0 拉到 1，可见数从 8 增至 48。沿前四项手算地址序列，应该依次落在 A、B、A+24、B+24。若只需随机访问粒子，可以比较一次数组索引与多次链式读取的成本。

**排查方法**　颜色隔项错乱通常值得先检查节点步幅和奇偶分配。若地址为空，检查缓冲用途及分配时的设备地址标志。两个缓冲必须一直存活到最后一次读取完成。

## 构建与运行

按[构建指南](../../document/BUILD_Windows.md)配置后，从仓库根目录执行。

```powershell
cmake --build build --config Release --target 75_BufferDeviceAddress
.\build\examples\Release\75_BufferDeviceAddress.exe
python tools/validate_examples.py --only 75 --exercise --frames 7 --capture
```

主要接口为 `bufferDeviceAddress / scalarBlockLayout`。Android 版通过设备能力检查后可从目录启动。

---

[回到示例目录](../common/modern/README.md) · [上一例 · 时间线信号量与同步 2](../74_TimelineSubmission/README.md) · [下一例 · 可变长度描述符数组与非一致索引](../76_BindlessMaterials/README.md)
