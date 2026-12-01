[中文说明](README.md)

# ApexSenseBridge — Da Miao Mod (APEX 3)

![Flydigi APEX 3 connected over the 2.4 GHz dongle, with the tray app showing "bridge ready"](assets/apex3-bridge-demo.jpg)

## 1. About

ApexSenseBridge Da Miao Mod brings native PlayStation 5 DualSense input and
feedback to the **Flydigi APEX 3 (k1)** on Windows: the APEX 3 is bridged into
a virtual DualSense, with adaptive triggers, rumble and trigger force feedback
fully working.

This is a third-party mod of
[ReynArts/ApexSenseBridge](https://github.com/ReynArts/ApexSenseBridge)
(repository name `ApexSenseBridgeFor3`), based on upstream v1.1.0
(`e9cf1c0`). All credit for the engine and the original Flydigi protocol work
goes to **ReynArts** and the upstream contributors; this repository only adds
APEX 3 support and is not maintained by the upstream author.

**What this mod adds over upstream:**

1. **Flydigi APEX 3 (k1, DeviceType 24) support** — the APEX 3 shares the
   classic V1 vendor protocol family with the APEX 4 (`04B4:2412` MI_02 /
   `0xFFA0`); input decoding, triggers, rumble and calibration reuse the
   APEX 4 code paths.
2. **Identity cache** — the APEX 3 dongle answers the one-shot `0xEC`
   identity query only once per enumeration; the first verified identity is
   cached locally (10 minutes, fingerprint-matched) and reused when the
   device goes silent.
3. **Zero-padding trim for narrower output reports** — lets the APEX 3
   dongle's 12-byte vendor output interface carry the 15-byte trigger
   reports (trimmed only when the excess is all zero padding; reports with
   real data beyond the width are still rejected with an explicit error).

Both connection modes were verified on real hardware (including adaptive
triggers and full bridge startup):

| Connection | Identify | Input | Adaptive triggers | Rumble | Virtual DualSense |
|---|---|---|---|---|---|
| Wired USB (DInput) | ✅ | ✅ | ✅ | ✅ | ✅ |
| 2.4 GHz dongle (DInput) | ✅ (identity cache) | ✅ | ✅ (padding trim) | ✅ | ✅ |

## 2. Installation

> **Compatibility**: this engine requires upstream **v1.1.0**. Do not use it
> with any other upstream version.

1. **Install the upstream v1.1.0 release** (drivers, ViGEmBus, VIIPER,
   HidHide, tray app):
   <https://github.com/ReynArts/ApexSenseBridge/releases/tag/v1.1.0>
2. **Replace the engine**: download `ApexSenseBridge.exe` from this
   repository's [Releases](https://github.com/window227/ApexSenseBridgeFor3/releases)
   (self-contained, no extra DLLs) and copy it over the file of the same
   name in the upstream install directory.
3. **Connect the controller** in **DInput mode** — USB cable or 2.4 GHz
   dongle. If the dongle was previously paired in another mode, re-pair it
   after switching modes.

That's it — use the tray app's forced bridge to start playing.

## 3. Other

### Verifying recognition

```
ApexSenseBridge.exe list
ApexSenseBridge.exe identify
```

Expected output:

```
Verified: Apex 4 (Apex 3 k1, DeviceType 24, firmware 0x...)
Connection: wired (raw 1)     # USB
Connection: dongle (raw 0)    # 2.4 GHz dongle
```

The tray app will show the controller with the APEX 4 appearance (the
engine reports itself as `Apex 4 (Apex 3 k1, ...)` so the unmodified
upstream tray keeps working).

### Starting the bridge from the command line

```
ApexSenseBridge.exe bridge-triggers 0
```

### Testing adaptive triggers (works over the dongle too)

```
ApexSenseBridge.exe test-trigger --side both --mode resistance --level 2 --seconds 3
ApexSenseBridge.exe test-trigger --side both --mode sniper --level 3 --seconds 5
ApexSenseBridge.exe test-trigger --side both --mode normal --seconds 1   :: reset
```

Options: `--side lt|rt|both`, `--mode resistance|sniper|recoil|bow|normal`,
`--level 1-4`, `--seconds 0-60`, plus `--start`/`--force 0-255` for precise
control. Close the tray app and any running bridge first, or the two
writers will fight over the device.

### Troubleshooting

- **"No valid command 0xEC" on identify**: the identity cache normally
  covers this; if the cache has expired (10 minutes), unplug/replug the
  dongle or power-cycle the controller.
- **Recognition problems**: delete
  `%LOCALAPPDATA%\ApexSenseBridge\apex-identity-cache.txt` to rule out a
  stale cache.
- Full upstream documentation (tray settings, troubleshooting) lives in the
  [upstream repository](https://github.com/ReynArts/ApexSenseBridge).

### Building from source

Requires CMake ≥ 3.20 and MSVC or MinGW-w64. MinGW builds statically link
the runtime (`-static`), producing a self-contained executable.

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

### License

Distributed under **GPL-3.0-or-later** (see [LICENSE](LICENSE)); the linked
VIIPER runtime is GPL-3.0. Patched components from VIIPER, usbip-win2 and
HidHide are covered by
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
