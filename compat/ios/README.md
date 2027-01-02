# iOS / iPadOS Native Shell (`compat/ios/`)

Unified single-app iOS/iPadOS shell for **ZuLuxer v0.1.3** (converting legal **Zuma Deluxe** + **Luxor** `data/data.mjz` into **Zuma Luxor Enhanced** at native `640x480`), reusing `compat/common/`, `compat/native_runtime/`, and shared Clay UI.

## Supported OS Range & Stack
- **Architectures**: `arm64` (iPhone & iPad; unsigned/sideloadable `.ipa` for device, `arm64` `.app` for Simulator)
- **Minimum OS**: **iOS / iPadOS 13.0** (`MinimumOSVersion=13.0`)
- **Window & Input**: UIKit + `CAEAGLLayer` (`EAGLContext` OpenGL ES 2.0) + multi-touch aiming/shooting + two-finger/button ball swap
- **Runtime / Zero-JIT Policy**: Stock non-jailbroken iOS automatically runs in strict **W^X Zero-JIT mode** (`zc_x86_patch_exec.c` + native C blitter acceleration). When `CS_DEBUGGED` is detected (AltJIT, SideStore, StikJIT, Xcode debugger, or Simulator), `.zcaot` bundles activate via `MAP_JIT`
- **Audio**: CoreAudio `AudioQueue` (`AudioToolbox`) + optional embedded `libopenmpt`
- **Storage**: Dual `UIDocumentPickerViewController` folder pickers with persistent security-scoped bookmarks for both **Zuma Deluxe** and **Luxor** (`data/data.mjz`), plus Files app sharing (`UIFileSharingEnabled=YES`, zero bundled copyrighted game assets)
- **Sidecar Modules**: **18** ZuLuxer Win32 sidecar DLLs (includes `zumaluxorport.dll`, `zumaextraadv.dll`, `zumapopup.dll`, and 7-color `zumaextracolor.dll`; no WebP modules)

## Build
```bash
# Unsigned device .ipa (sideload via AltStore, SideStore, Sideloadly, TrollStore, or Xcode)
bash compat/ios/build_ios.sh --full --device

# iOS Simulator .app (launch with xcrun simctl)
bash compat/ios/build_ios.sh --full --sim
```
