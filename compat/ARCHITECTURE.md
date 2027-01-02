# ZuLuxer Cross-Platform Compatibility Layer (`compat/`)

`compat/` isolates all non-Windows compatibility targets (**Android**, **Linux**, **macOS**, **iOS**) from the Windows native codebase (`src/`, `CMakeLists.txt`, `build_app_full.bat`, `res/`).

## Core Principle: Real `Zuma.exe` PE32 Execution + User-Supplied `data.mjz`

`ZuLuxer` (`v0.1.3`) transforms a user-owned *Zuma Deluxe* v1.0.0.1 installation plus user-supplied *Luxor* (`data.mjz`) into **Zuma Luxor Enhanced** without bundling proprietary PopCap or MumboJumbo executables, `.pak` archives, or `data.mjz` assets:

1. **Unified Single-APK Android App (`ZuLuxer.apk`, `com.rizkybayuu.zuluxer`, Android 8.0–16+, `API 26+`, `16 KB` page-aligned)**:
   - Combines the `nicbarker/clay` OpenGL ES 2.0 Patcher and integrated native Runner inside a single Multi-ABI (`arm64-v8a` + `x86_64`) v2/v3-signed APK (`0` nested APKs, `0 REQUEST_INSTALL_PACKAGES`).
   - Synthesizes Luxor assets dynamically via `src/app/zl_luxor_synth.c` (including clean dialog header gradient fonts via `zl_load_deployed_font_src()`) and deploys all **`18` ZuLuxer sidecar DLLs** (`zumaluxorport.dll`, `zumaextraadv.dll`, `zumapopup.dll`, etc.; zero WebP modules).

2. **Cross-Platform Support Boundaries (Minimum / Maximum OS)**:
   - **Windows**: `XP SP3` (`NT 5.1`, PE Subsystem `5.1`, `-static`, pre-SSE2 fallback) -> `Windows 11` (`x64` WoW64 / `ARM64` Prism).
   - **Linux**: `x86_64 glibc >= 2.31` (CI Ubuntu 24.04 `glibc 2.39`, OpenGL 2.1 / GLES 2.0) -> latest rolling/LTS distros (Void `glibc 2.41`, SteamOS, etc.).
   - **Android**: `Android 8.0 Oreo` (`API 26`, `arm64-v8a` + `x86_64`) -> `Android 16+` (`targetSdk 34`, `16 KB` ELF page-aligned, ADPF API 33+, Game Mode).
   - **macOS**: Intel `x86_64` `10.9 Mavericks` / Apple Silicon `arm64` `11.0 Big Sur` -> `macOS 15 Sequoia / 26 Tahoe` (Cocoa/SDL2/OpenGL 2.1 + `.zcaot` `MAP_JIT`).
   - **iOS / iPadOS**: `13.0` (`arm64`) -> `18 / 26` latest (UIKit/GLES 2.0/CoreAudio `AudioQueue` `MixWithOthers`, Game Mode flags, stock Zero-JIT W^X interpreter + optional `CS_DEBUGGED` `.zcaot`).

3. **Native Runtime (`compat/native_runtime/`, `ZC_AOT_BUNDLE_VERSION = 7`)**:
   - Maps the patched `Zuma.exe` and all `18` `modules/*.dll` sidecars into a flat 2 GB guest arena with conflict-free `ImageBase` addresses (`0` overlaps), Patch-Time AOT ELF64 (`libzuma_aot.so` / `.zcaot`, `.reloc` auto-seeding), `DDImage` blitter acceleration, ARM64 NEON `pal8` paths, GLES `.bgr` shader swizzle + double-buffered swap, Android ADPF `APerformanceHintManager` (API 33+), `AAUDIO_ALLOW_CAPTURE_BY_ALL`, and 5-OS synchronous crash capture (`crash.txt` + native Error UI).

## Directory Boundaries

- `compat/common/`: Host-agnostic helpers (`zc_platform.h`, `zc_edition_caps.h`, `zc_vfs.{h,c}`, `zc_curv.{h,c}`, `zc_ico_extract.{h,c}`, `zc_android_pe_patcher.{h,c}`, `zc_android_image_scaler.{h,c}`, `zc_brand_icons.h`).
- `compat/native_runtime/`: Patch-Time AOT ELF64 compiler (`ZC_AOT_BUNDLE_VERSION = 7`), ARM64/x86_64 emitters, unique-attribute resolver, flat PE32 loader, Win32/DirectDraw/BASS/GDI shim, x86-32/x87/SSE2 interpreter, native blitter acceleration, and runner orchestrator.
- `compat/pe_runtime/`: Reference desktop PE loader and Win32 runtime shim components.
- `compat/android/`: Unified Single-APK Multi-ABI (`arm64-v8a` + `x86_64`) patcher/runner app (`com.rizkybayuu.zuluxer`), OpenMPT+AAudio JNI, ADPF hints, Game Mode config, and `build_android_pc.sh` / `build_android.sh`.
- `compat/linux/`: Linux native `x86_64` Clay GUI, CLI patcher (`--luxor-dir`), SDL2/GLES2 runner, Module Checker, Error UI, standalone game `.AppImage` builder, and `build_linux.sh`.
- `compat/macos/`: Active native macOS Cocoa/SDL2/OpenGL 2.1 port (`arm64` / `x86_64` / Universal `.app`) and `build_macos.sh`.
- `compat/ios/`: Active native iOS/iPadOS UIKit/GLES2/CoreAudio port (`arm64` `.ipa`) and `build_ios.sh`.
