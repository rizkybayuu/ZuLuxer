# ZuLuxer (v0.1.1)

> **Version:** 0.1.1  
> **Target Games:** *Zuma Deluxe* v1.0.0.1 (GameHouse / PopCap / Steam / RealArcade / UPX PE Builds) + *Luxor* (`data.mjz` asset package)  
> **Architecture:** 32-bit x86 Pure-C Dynamic PE Binary Patching + 17 Modular Sidecar DLLs + Native Patch-Time AOT ELF64 Runtime  
> **Project Scope:** Standalone Patcher & Porting Framework for **Zuma Luxor Enhanced**  
> **Developer:** [Rizky Bayuu](https://github.com/rizkybayuu)  
> **Repositories:** [GitHub](https://github.com/rizkybayuu/ZuLuxer) | [GitLab](https://gitlab.com/rizkybayuu/ZuLuxer)  
> **License:** [GPLv3 License (with Interoperability Exception)](LICENSE.md)  
> **Changelog:** [CHANGELOG.md](CHANGELOG.md)

**ZuLuxer** is a standalone reverse-engineering and modding patcher that transforms a user-owned *Zuma Deluxe* (v1.0.0.1) installation into **Zuma Luxor Enhanced** by combining dynamic PE runtime patching, **17 modular sidecar DLLs**, and user-supplied *Luxor* assets (`data.mjz`).

Neither this repository nor its release artifacts contain proprietary PopCap or MumboJumbo executables, `.pak` archives, `data.mjz` files, or commercial audio assets. Users must supply their own legal copies of *Zuma Deluxe* and *Luxor* (`data.mjz`).

---

## Supported Operating Systems & Platform Compatibility

| Platform | Supported OS Versions | CPU / ABI & Binary Packaging | Runtime Engine & Key Requirements |
| :--- | :--- | :--- | :--- |
| **Windows** | **Windows XP SP3+** (32-bit & 64-bit editions) | **32-bit x86** (`x64` via WoW64); `ZuLuxer.exe` + `modules\*.dll` (`PE Subsystem 5.1`, `-march=i686 -mno-sse -mno-sse2 -mstackrealign`) | Native Win32 PE execution with zero Vista+ static imports, on-demand UAC (`asInvoker`), and INI config (`properties/zucomplexconf.ini`). |
| **Linux** | Modern **`x86_64` glibc distributions** (Ubuntu, Debian, Fedora, Arch, Void Linux, SteamOS, etc.) | **`x86_64`** (`ZuLuxer.AppImage` or `ZuLuxer-v0.1.1-linux-x86_64-64bit.tar.gz`) | Native **Patch-Time AOT ELF64** (`libzuma_aot.so`) + SDL2 / OpenGL ES 2.0 / GL 2.1 (`0` Wine, `0` Box64, `0` runtime JIT), OpenMPT audio. |
| **Android** | **Android 8.0+** (`API 26+`, `targetSdk 34`) | Multi-ABI **`arm64-v8a` + `x86_64`** Unified APK (`ZuLuxer.apk`), `16 KB` ELF page-aligned | Native **Patch-Time AOT ELF64** + OpenGL ES 2.0 + OpenMPT/AAudio (`0` Wine/Box64, `0` RWX). |
| **macOS** | **macOS 11.0+** (`arm64`) / **macOS 10.14+** (`x86_64`) | Native `.app` bundle (`ZuLuxer-v0.1.1-macos-<arch>-64bit.tar.gz`) | Native Cocoa/SDL2 runtime + Patch-Time AOT. Ad-hoc signed. |
| **iOS** | **iOS 15.0+** | **`arm64`** (`ZuLuxer-v0.1.1-ios-arm64-64bit.ipa`) | Native UIKit/Metal/GLES runtime + bundled sidecar module set. |

---

## Sidecar Modules (17 Total)

1. `zumadllchecker.dll` — Pre-launch module integrity & dependency checker (interactive `[Sidecars]` toggles).
2. `zumaextracolor.dll` — Extended sphere color palette support.
3. `zumacustommap.dll` — Custom Map, Custom Skin, and Custom Map & Skin label detection.
4. `zumacplxcredit.dll` — Mod credits dialog integration.
5. `zumatestingkit.dll` — Developer testing & diagnostic utilities.
6. `zumadisplay.dll` — Widescreen / custom viewport resolution & aspect ratio scaling (`.zres`).
7. `zumareshandler.dll` — Layered resource override handler (`imagescustomres/`, `cached_images/`).
8. `zumapriority.dll` — Extended curve priority depth layers.
9. `zumablends.dll` — Extended blend-mode rendering pipeline.
10. `zumapathattr.dll` — Extended path attributes (`ZPV1` float32 trailers, teleport & loose spacing).
11. `zumaextraoption.dll` — Additional in-game options & `[Sidecars]` toggle sync.
12. `zumacolorblind.dll` — Colorblind symbol overlays (embedded official `_baSymbol.jpg` / `_baDotSymbol.jpg`).
13. `zumaerrorreport.dll` — Structured crash / fatal error reporting dialog.
14. `zumaextraskin.dll` — Custom frog/skin asset routing.
15. `zumacustompath.dll` — Custom path & curve loader.
16. `zumaluxorport.dll` — *Luxor* gameplay, theme, and `data.mjz` asset bridge.
17. `zumaextraadv.dll` — Multi-mode `<AdventureMode>` progression selector (`<StageProgression>`, `<StageProgression2>`, etc.).

---

## Usage

### Requirements
- A clean, user-owned installation of **Zuma Deluxe** (`Zuma.exe`).
- A user-owned copy of **Luxor** containing **`data.mjz`** (either select the Luxor folder or point directly to `data.mjz`).

### Patching
1. Launch `ZuLuxer` (or install via **ZuLauncher**).
2. Select your *Zuma Deluxe* folder and your *Luxor* folder / `data.mjz`.
3. Choose your desired resolution, edition mode (`Full-Game` or `Patch-Only`), and optional sidecars.
4. Click **Patch Zuma Deluxe** to apply the patch non-destructively (original files are preserved in `bak/`).

---

## Building from Source

### Windows (MinGW32 / CMake)
```bash
cmake -B build_win32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw32.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build_win32 --parallel
```

### Linux (`x86_64` AppImage)
```bash
bash compat/linux/build_linux.sh
```

### macOS & iOS
```bash
bash compat/macos/build_macos.sh --arm64
bash compat/ios/build_ios.sh
```

### Android
```bash
bash compat/android/build_android.sh
```

---

## Credits

- **Rizky Bayuu** — Project Lead, Software Developer, Reverse Engineer, Concept Designer & Level Designer
- **Alex Zuma** — Level Designer
- **MumboJumbo, LLC** — Original *Luxor* game & credits
- **PopCap Games, Inc.** — Original *Zuma Deluxe* game & credits

---

## License

Licensed under the **GNU General Public License v3.0 (GPLv3)** with Section 7 Non-Commercial Runtime Interoperability Exception. See [LICENSE.md](LICENSE.md).
