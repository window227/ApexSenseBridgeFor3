[中文说明](README.md)

# ApexSenseBridgeFor3 — APEX 3 Community Fork

Native PlayStation 5 DualSense input and feedback on Windows for the
**Flydigi APEX 3 (k1)** controller, built on top of
[ReynArts/ApexSenseBridge](https://github.com/ReynArts/ApexSenseBridge).

> **Community fork** — upstream baseline: `e9cf1c0` (v1.1.0).
> All credit for the engine, the tray app and the original Flydigi protocol
> work goes to **ReynArts** and the upstream contributors. This fork only
> adds APEX 3 support; it is not maintained by the upstream author.
> Full upstream documentation (installation, tray settings, all controller
> models, troubleshooting) lives in the
> [upstream repository](https://github.com/ReynArts/ApexSenseBridge).

## What this fork adds

1. **Flydigi APEX 3 (k1, DeviceType 24) support** — the APEX 3 shares the
   classic V1 vendor protocol family with the APEX 4: same `04B4:2412`
   MI_02 vendor interface (`usage page 0xFFA0`), identity via command `0xEC`,
   state via report `0x04`. Input decoding, adaptive triggers, rumble and
   calibration reuse the APEX 4 code paths.
2. **Identity cache** — the APEX 3 dongle answers the one-shot `0xEC`
   identity query only right after enumeration; afterwards it only streams
   `0x04` state reports. The first verified identity is cached to
   `%LOCALAPPDATA%\ApexSenseBridge\apex-identity-cache.txt` (10 minutes,
   fingerprint-matched) so bridge startup also works after the identity
   window has closed.
3. **Zero-padding trim for narrower vendor output reports** — protocol
   reports whose bytes beyond the interface's output width are all zero are
   trimmed to the interface width instead of being rejected. This lets the
   APEX 3 dongle's 12-byte vendor output interface carry the 15-byte
   trigger reports. Reports with real data beyond the width are still
   rejected with an explicit error.

Both connection modes were verified on real hardware, including adaptive
triggers and full bridge startup:

| Connection | Identify | Input | Adaptive triggers | Rumble | Virtual DualSense |
|---|---|---|---|---|---|
| Wired USB (DInput) | ✅ | ✅ | ✅ (32-byte output) | ✅ | ✅ |
| 2.4 GHz dongle (DInput) | ✅ (identity cache) | ✅ | ✅ (padding trim) | ✅ | ✅ |

Use **DInput mode** on the controller. If the dongle was previously paired
in another mode, re-pair it after switching modes.

## Usage

### Setup

1. Install the upstream release first (drivers, ViGEmBus, VIIPER, HidHide,
   tray app): <https://github.com/ReynArts/ApexSenseBridge/releases>
2. Replace the engine executable with this fork's build (from the Release
   assets below, or your own build). The unmodified upstream
   `ApexSenseBridgeTray.exe` only recognises Apex 4/5/6, so the engine
   reports itself as `Apex 4 (Apex 3 k1, ...)` to keep the tray working
   unchanged.
3. Connect the controller in DInput mode (USB cable or 2.4 GHz dongle).

### Verify recognition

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

If the controller was already identified once and the device has gone
silent (all `0x04` state reports, no `0xEC`), `identify` transparently
reuses the cached identity.

### Test adaptive triggers (works over the dongle too)

```
ApexSenseBridge.exe test-trigger --side both --mode resistance --level 2 --seconds 3
ApexSenseBridge.exe test-trigger --side both --mode sniper --level 3 --seconds 5
ApexSenseBridge.exe test-trigger --side both --mode normal --seconds 1   :: reset
```

Options: `--side lt|rt|both`, `--mode resistance|sniper|recoil|bow|normal`,
`--level 1-4`, `--seconds 0-60`, plus `--start`/`--force 0-255` for
precise control. Close the tray app and any running bridge first, or the
two writers will fight over the device.

### Start the bridge

Use the tray app's forced bridge, or from a terminal:

```
ApexSenseBridge.exe bridge-triggers 0
```

## Building from source

Requires CMake ≥ 3.20 and MSVC or MinGW-w64 (GCC/Clang). MinGW builds
additionally pass `-fno-strict-aliasing` (the Core Audio COM code relies
on it).

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## License

Distributed under **GPL-3.0-or-later** (see [LICENSE](LICENSE)); the linked
VIIPER runtime is GPL-3.0. The upstream README previously stated MIT, but
the upstream `LICENSE` file and third-party components govern the binaries.
Patched components from VIIPER, usbip-win2 and HidHide are covered by
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
