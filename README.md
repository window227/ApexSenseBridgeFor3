[English](README.en.md)

# ApexSenseBridge 大喵修改版 — 飞智八爪鱼3

![飞智八爪鱼3 通过 2.4G 接收器接入，托盘程序显示「桥接已就绪」](assets/apex3-bridge-demo.jpg)

## 一、软件简介

ApexSenseBridge 大喵修改版在 Windows 上为**飞智八爪鱼3（k1）**提供原生 PS5
DualSense 输入与反馈：八爪鱼3 的输入被桥接为虚拟 DualSense，自适应扳机、震动、
扳机力反馈全部可用。

本项目是 [ReynArts/ApexSenseBridge](https://github.com/ReynArts/ApexSenseBridge)
的第三方修改版（仓库名 `ApexSenseBridgeFor3`），基于上游 v1.1.0（`e9cf1c0`）。
引擎与原飞智协议工作全部归功于**ReynArts** 及上游贡献者，本仓库仅新增八爪鱼3
支持，非上游作者维护。

**相对上游新增的内容：**

1. **八爪鱼3（k1，DeviceType 24）支持** — 八爪鱼3 与八爪鱼4 同属 classic V1
   厂商协议族（`04B4:2412` MI_02 / `0xFFA0`），复用八爪鱼4 的输入解码、
   扳机、震动与校准代码路径。
2. **身份缓存** — 八爪鱼3 接收器只回答一次 `0xEC` 身份查询；首次验证结果
   缓存到本地（10 分钟、指纹匹配），设备静默后桥接启动自动复用。
3. **窄接口零填充裁剪** — 使八爪鱼3 接收器 12 字节的厂商输出通道可以承载
   15 字节的扳机命令（超出部分全为零填充才裁剪，含真实数据仍明确报错）。

以下两种连接方式均已真机验证（含自适应扳机与完整桥接）：

| 连接方式 | 识别 | 输入 | 自适应扳机 | 震动 | 虚拟 DualSense |
|---|---|---|---|---|---|
| USB 有线（DInput） | ✅ | ✅ | ✅ | ✅ | ✅ |
| 2.4G 接收器（DInput） | ✅（身份缓存） | ✅ | ✅（零填充裁剪） | ✅ | ✅ |

## 二、安装说明

> **兼容性**：本引擎必须配合上游 **v1.1.0** 使用，请勿用于其他上游版本。

1. **安装上游 v1.1.0 发行版**（驱动、ViGEmBus、VIIPER、HidHide、托盘程序）：
   <https://github.com/ReynArts/ApexSenseBridge/releases/tag/v1.1.0>
2. **替换引擎**：从本仓库 [Release](https://github.com/window227/ApexSenseBridgeFor3/releases)
   下载 `ApexSenseBridge.exe`（自包含，无需额外 DLL），复制到上游安装目录
   覆盖同名文件。
3. **连接手柄**：使用 **D 模式（DInput）**，USB 线或 2.4G 接收器均可。
   接收器若曾以其他模式配对，切换模式后需重新配对。

安装完成，直接用托盘程序的强制桥接进入游戏即可。

## 三、其它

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

托盘程序界面中手柄会显示为八爪鱼4 的样式（引擎自报
`Apex 4 (Apex 3 k1, ...)` 以兼容未改动的原版托盘）。

### 命令行启动桥接

```
ApexSenseBridge.exe bridge-triggers 0
```

### 测试自适应扳机（接收器下同样可用）

```
ApexSenseBridge.exe test-trigger --side both --mode resistance --level 2 --seconds 3
ApexSenseBridge.exe test-trigger --side both --mode sniper --level 3 --seconds 5
ApexSenseBridge.exe test-trigger --side both --mode normal --seconds 1   :: 复位
```

参数：`--side lt|rt|both`、`--mode resistance|sniper|recoil|bow|normal`、
`--level 1-4`、`--seconds 0-60`，另有 `--start`/`--force 0-255` 精确控制。
测试前先关闭托盘程序和正在运行的桥接，否则两个写入方会互相覆盖。

### 常见问题

- **识别报 "No valid command 0xEC"**：正常情况下身份缓存会自动兜底；若
  缓存过期（10 分钟），重新拔插接收器或开关手柄即可。
- **识别异常**：可删除 `%LOCALAPPDATA%\ApexSenseBridge\apex-identity-cache.txt`
  排除缓存干扰。
- 完整的上游文档（托盘设置、故障排查等）见
  [上游仓库](https://github.com/ReynArts/ApexSenseBridge)。

### 从源码构建

需要 CMake ≥ 3.20 以及 MSVC 或 MinGW-w64。MinGW 构建会自动静态链接运行库
（`-static`），产物自包含。

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

### 许可证

以 **GPL-3.0-or-later** 分发（见 [LICENSE](LICENSE)）；链接的 VIIPER 运行时
为 GPL-3.0。VIIPER、usbip-win2、HidHide 的补丁组件见
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
