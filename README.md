[English](README.en.md)

# ApexSenseBridgeFor3 — 飞智八爪鱼3 社区增强版

在 Windows 上为**飞智八爪鱼3（k1）**提供原生 PS5 DualSense 输入与反馈，
基于 [ReynArts/ApexSenseBridge](https://github.com/ReynArts/ApexSenseBridge) 构建。

> **社区 fork** — 上游基线：`e9cf1c0`（v1.1.0）。
> 引擎、托盘程序及原飞智协议工作全部归功于 **ReynArts** 及上游贡献者，
> 本仓库仅新增八爪鱼3 支持，非上游作者维护。
> 完整的上游文档（安装、托盘设置、全部手柄型号、故障排查）见
> [上游仓库](https://github.com/ReynArts/ApexSenseBridge)。

## 本 fork 新增的内容

1. **飞智八爪鱼3（k1，DeviceType 24）支持** — 八爪鱼3 与八爪鱼4 同属
   classic V1 厂商协议族：同样的 `04B4:2412` MI_02 厂商接口
   （usage page `0xFFA0`），身份查询命令 `0xEC`，状态报告 `0x04`。
   输入解码、自适应扳机、震动与校准直接复用八爪鱼4 的代码路径。
2. **身份缓存** — 八爪鱼3 的接收器只在刚枚举时回答一次 `0xEC` 身份查询，
   之后只持续发送 `0x04` 状态报告。首次验证成功的身份会缓存到
   `%LOCALAPPDATA%\ApexSenseBridge\apex-identity-cache.txt`（10 分钟有效，
   按 VID/PID/接口/产品/序列号指纹匹配），设备沉默后桥接启动会自动复用缓存。
3. **窄接口零填充裁剪** — 协议报告中超出接口输出宽度的部分若全为零填充，
   则裁剪到接口宽度后发送，而不是直接拒绝。这使八爪鱼3 接收器 12 字节的
   厂商输出通道可以承载 15 字节的扳机命令。若超出部分含真实数据，
   仍会明确报错，绝不静默丢数据。

两种连接方式均已真机验证（含自适应扳机与完整桥接启动）：

| 连接方式 | 识别 | 输入 | 自适应扳机 | 震动 | 虚拟 DualSense |
|---|---|---|---|---|---|
| USB 有线（DInput） | ✅ | ✅ | ✅（output 32 字节） | ✅ | ✅ |
| 2.4G 接收器（DInput） | ✅（身份缓存） | ✅ | ✅（零填充裁剪） | ✅ | ✅ |

手柄请使用 **D 模式（DInput）**。如果接收器之前以其他模式配对过，
切换模式后需要重新配对。

## 使用方式

### 安装

1. 先安装上游发行版（驱动、ViGEmBus、VIIPER、HidHide、托盘程序）：
   <https://github.com/ReynArts/ApexSenseBridge/releases>
2. 用本 fork 构建的引擎替换其可执行文件（见下方 Release 附件，或自行编译）。
   原版 `ApexSenseBridgeTray.exe` 只认 Apex 4/5/6，因此引擎会自报为
   `Apex 4 (Apex 3 k1, ...)`，让未改动的托盘程序照常工作。
3. 以 DInput 模式连接手柄（USB 线或 2.4G 接收器）。

### 验证识别

```
ApexSenseBridge.exe list
ApexSenseBridge.exe identify
```

预期输出：

```
Verified: Apex 4 (Apex 3 k1, DeviceType 24, firmware 0x...)
Connection: wired (raw 1)     # USB
Connection: dongle (raw 0)    # 2.4G 接收器
```

如果手柄已被识别过一次、设备已进入静默状态（全是 `0x04` 状态报告、
无 `0xEC` 回复），`identify` 会自动复用缓存的身份。

### 测试自适应扳机（接收器下同样可用）

```
ApexSenseBridge.exe test-trigger --side both --mode resistance --level 2 --seconds 3
ApexSenseBridge.exe test-trigger --side both --mode sniper --level 3 --seconds 5
ApexSenseBridge.exe test-trigger --side both --mode normal --seconds 1   :: 复位
```

参数：`--side lt|rt|both`（左/右/双扳机）、
`--mode resistance|sniper|recoil|bow|normal`、`--level 1-4`（力度档位）、
`--seconds 0-60`，另有 `--start`/`--force 0-255` 可精确指定起阻点与力度。
测试前请先关闭托盘程序和正在运行的桥接，否则两个写入方会互相覆盖。

### 启动桥接

使用托盘程序的强制桥接，或在命令行：

```
ApexSenseBridge.exe bridge-triggers 0
```

## 从源码构建

需要 CMake ≥ 3.20 以及 MSVC 或 MinGW-w64（GCC/Clang）。MinGW 构建额外
传入 `-fno-strict-aliasing`（Core Audio COM 代码依赖此项）。

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## 许可证

以 **GPL-3.0-or-later** 分发（见 [LICENSE](LICENSE)）；链接的 VIIPER
运行时为 GPL-3.0。上游 README 曾写为 MIT，但以 LICENSE 文件与第三方
组件的实际许可证为准。VIIPER、usbip-win2、HidHide 的补丁组件见
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
