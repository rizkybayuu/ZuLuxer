# ZuLuxer (v0.1.3)

> **Version:** 0.1.3  
> **Target Games:** *Zuma Deluxe* v1.0.0.1 (GameHouse / PopCap / Steam / RealArcade / UPX PE Builds) + *Luxor* (`data.mjz` asset package)  
> **Architecture:** 32-bit x86 Pure-C Dynamic PE Binary Patching + 18 Modular Sidecar DLLs + Native Patch-Time AOT ELF64 Runtime (`ZC_AOT_BUNDLE_VERSION = 7`)  
> **Project Scope:** Standalone Patcher & Porting Framework for **Zuma Luxor Enhanced**  
> **Developer:** [Rizky Bayuu](https://github.com/rizkybayuu)  
> **Repositories:** [GitHub](https://github.com/rizkybayuu/ZuLuxer) | [GitLab](https://gitlab.com/rizkybayuu/ZuLuxer)  
> **Community Discord:** [discord.gg/8cgTdExQUJ](https://discord.gg/8cgTdExQUJ)  
> **Changelog:** [CHANGELOG.md](CHANGELOG.md)  
> **Security & Signing Policy:** [SECURITY.md](SECURITY.md) | [docs/SIGNING_AND_TRUST.md](docs/SIGNING_AND_TRUST.md)  
> **License:** [GPLv3 License (with Interoperability Exception)](LICENSE.md)

**ZuLuxer** is a standalone reverse-engineering and modding patcher that transforms a user-owned *Zuma Deluxe* (v1.0.0.1) installation into **Zuma Luxor Enhanced** by combining dynamic PE runtime patching, **18 modular sidecar DLLs**, and user-supplied *Luxor* assets (`data.mjz`).

Neither this repository nor its release artifacts contain proprietary PopCap or MumboJumbo executables, `.pak` archives, `data.mjz` files, or commercial audio assets. Users must supply their own legal copies of *Zuma Deluxe* and *Luxor* (`data.mjz`).

---

## Supported Operating Systems & Minimum / Maximum Specifications

| Platform | Minimum Supported OS | Maximum / Latest Tested OS | CPU / ABI & Binary Packaging | Runtime Engine & Key Requirements |
| :--- | :--- | :--- | :--- | :--- |
| **Windows** | **Windows XP SP3** (`NT 5.1`, 32-bit & 64-bit) | **Windows 11 (`24H2`/`25H2` -- no hard upper cap)**; `x64` via WoW64 & `ARM64` via Prism | **32-bit `x86` (`i686`)** (`ZuLuxer.exe` + 18 `modules\*.dll`; `PE Subsystem 5.1`, `-mno-sse -mno-sse2 -mstackrealign`) | Native Win32 PE execution with zero Vista+ static imports, on-demand UAC (`asInvoker`), INI config (`properties/zucomplexconf.ini`). |
| **Linux** | **`x86_64` glibc `>= 2.31` / CI Ubuntu 24.04 (`glibc 2.39`), Kernel `>= 4.15`**, OpenGL 2.1 / GLES 2.0 | **Latest rolling & LTS `x86_64` distros** (Void `glibc 2.41`, Arch, Fedora 41+, Ubuntu 24.04/25.04+, Debian 12/13, SteamOS -- no hard upper cap) | **`x86_64`** (`ZuLuxer.AppImage` / `ZuLuxer-v0.1.3-linux-x86_64-64bit.tar.gz`) | Native **Patch-Time AOT ELF64** (`libzuma_aot.so`) + SDL2 / OpenGL ES 2.0 / GL 2.1 (`0` Wine, `0` Box64, `0` runtime JIT), OpenMPT audio. |
| **Android** | **Android 8.0 Oreo (`API 26`, `minSdkVersion 26`)** *(32-bit & Android `<= 7.1` unsupported)* | **Android 16 (`API 36` & newer -- no hard upper cap)**; `targetSdkVersion 34`, `compileSdk 35`, `16 KB` ELF page-aligned | Multi-ABI **`arm64-v8a` + `x86_64`** Unified APK (`ZuLuxer.apk`, `com.rizkybayuu.zuluxer`) | Native **Patch-Time AOT ELF64** + OpenGL ES 2.0 + OpenMPT/AAudio (`0` Wine/Box64, `0` RWX), ADPF `APerformanceHintManager` (API 33+), Game Mode, `MANAGE_EXTERNAL_STORAGE`. |
| **macOS** | **Intel `x86_64`:** **OS X 10.9 Mavericks**<br>**Apple Silicon `arm64`:** **macOS 11.0 Big Sur** | **macOS 15 Sequoia / macOS 26 Tahoe (latest -- no hard upper cap while OpenGL 2.1 is present)** | **`x86_64`**, **`arm64`**, or **Universal (`arm64;x86_64`)** `.app` (`ZuLuxer-v0.1.3-macos-<arch>-64bit.tar.gz`) | Native Cocoa/SDL2 runtime + Patch-Time AOT (`.zcaot`, `MAP_JIT` on `arm64`), ad-hoc signed, self-contained `Contents/Frameworks/`. |
| **iOS & iPadOS** | **iOS / iPadOS 13.0** (`MinimumOSVersion 13.0`) | **iOS / iPadOS 18 / 26 (latest -- no hard upper cap)** | **`arm64`** unsigned/sideloadable `.ipa` (`ZuLuxer-v0.1.3-ios-arm64-64bit.ipa`) | Native UIKit / OpenGL ES 2.0 (`CAEAGLLayer`) / CoreAudio (`MixWithOthers`) + bundled 18-module sidecar set + Game Mode flags. |

---

## Key Features & Architecture

- **Dynamic *Luxor* Asset Synthesis (`src/app/zl_luxor_synth.c`)**:
  - Reads your legal `data.mjz` package directly at patch time to synthesize Luxor backgrounds, spheres, pyramids, HUD elements, and clean dialog header gradient fonts (`zl_load_deployed_font_src()`).
- **Luxor Gameplay & Visual Port (`zumaluxorport.dll`)**:
  - Directional multi-curve pyramid hole masks (`HoleMgr::PlaceHole`), bytecode-signature-classified danger/eat flash rendering, and foreground cutout preservation (`ZPR_DrawOverlaysRange`) during level outro, pause, and transitions.
- **Multi-Mode Adventure Progression (`zumaextraadv.dll`)**:
  - Supports `<AdventureMode>` selector entries (`<StageProgression>`, `<StageProgression2>`, etc.) directly inside *Zuma Deluxe*.
- **Loading-Screen Tips Popup (`zumapopup.dll`)**:
  - Delayed 9-slice loading-screen tips popup with randomized tips, hover-pause, `<` / `>` / `X` controls, gold countdown bar, collapsible `? TIPS` pill on 4:3 screens, automatic compact Luxor button 3-slice rendering (`detect_btn_visual_bounds`), and `<LoadingPopup>` config in `properties/layout.xml`.
- **Native Runtime Overhaul (`ZC_AOT_BUNDLE_VERSION = 7`)**:
  - All 18 preferred `ImageBase` addresses separated (`0` overlaps), `.reloc` AOT auto-seeding, `DDImage` acceleration in `MemoryImage::Blt`/`FillRect`/`StretchBlt`/`BltRotated`, ARM64 NEON `pal8` blitting, GLES `.bgr` shader swizzle + double-buffered swap, Android ADPF `APerformanceHintManager` (API 33+, `16.67 ms` target), and `WayPointMgr::CalcPerp` crash guard (`0x004074B4`).
- **5-OS Native Crash Catcher & Error Reporter**:
  - `zumaerrorreport.dll` on Windows, native Linux Error UI, Android `libsigchain`-safe `SIGSEGV`/`SIGBUS`/`SIGFPE`/`SIGILL` handler -> `crash.txt` + `showErrorReportDialog`, and iOS POSIX fault handler -> `UIAlertController` with Copy Crash Log.
- **InGameHUD Alignment & Streaming Stability**:
  - Centered `StageName` (`y=23`), `ScoreText` (`y=25`), and `MenuBtn` (`y=5`) inside the 480p blue HUD bar, plus Android/iOS screen recording, Discord streaming, and Game Mode parity.

---

## Sidecar Modules (18 Total)

All 18 modules match `CMakeLists.txt` (`ZC_FULL_PACK_MODULES`) and are checked with identical parity across PC and mobile:

1. `zumadllchecker.dll` -- Pre-launch module integrity & dependency checker (interactive `[Sidecars]` toggles).
2. `zumaextracolor.dll` -- Extended sphere color palette support.
3. `zumacustommap.dll` -- Custom Map, Custom Skin, and Custom Map & Skin label detection.
4. `zumacplxcredit.dll` -- Mod credits dialog integration.
5. `zumatestingkit.dll` -- Developer testing & diagnostic utilities (`DevTester`).
6. `zumadisplay.dll` -- Widescreen / custom viewport resolution & aspect ratio scaling (`.zres`).
7. `zumareshandler.dll` -- Layered resource override handler (`imagescustomres/`, `cached_images/`).
8. `zumapriority.dll` -- Extended curve priority depth layers.
9. `zumablends.dll` -- Extended blend-mode rendering pipeline.
10. `zumapathattr.dll` -- Extended path attributes (`ZPV1` float32 trailers, teleport & loose spacing, `CalcPerp` guard).
11. `zumaextraoption.dll` -- Additional in-game options & `[Sidecars]` toggle sync.
12. `zumacolorblind.dll` -- Colorblind symbol overlays (embedded official `_baSymbol.jpg` / `_baDotSymbol.jpg`).
13. `zumaerrorreport.dll` -- Structured crash / fatal error reporting dialog (`crash.txt`).
14. `zumaextraskin.dll` -- Custom frog/skin asset routing.
15. `zumacustompath.dll` -- Custom path & curve loader.
16. `zumaluxorport.dll` -- *Luxor* gameplay, theme, pyramid cutout/flash, and `data.mjz` asset bridge.
17. `zumaextraadv.dll` -- Multi-mode `<AdventureMode>` progression selector (`<StageProgression>`, `<StageProgression2>`, etc.).
18. `zumapopup.dll` -- Loading-screen tips popup (`<LoadingPopup>`, randomized tips, `? TIPS` pill, compact Luxor 3-slice buttons).

See [docs/sidecar_dll_overview.md](docs/sidecar_dll_overview.md) for the full `ImageBase` map and module details.

---

## Requirements & Installation (All 5 Operating Systems)

### Prerequisites
- A clean, legally owned installation of **Zuma Deluxe** v1.0.0.1 (`Zuma.exe` or Steam `popcapgame1.exe`).
- A legally owned copy of **Luxor** containing **`data.mjz`** (select the Luxor folder or `data.mjz` directly).

### Method A (Recommended): Install via ZuLauncher
1. Install [**ZuLauncher**](https://github.com/rizkybayuu/ZuLauncher/releases) (`v0.2.3+`) for your OS.
2. Open **ZuLauncher**, select your clean *Zuma Deluxe* folder, and open the **ZuLuxer** wizard.
3. Choose your *Luxor* folder / `data.mjz`, resolution, and options. ZuLauncher isolates *Zuma Luxor Enhanced* inside `extras/` so your root *Zuma Deluxe* directory remains 100% Vanilla.

### Method B: Standalone Installation

Download from [GitHub Releases](https://github.com/rizkybayuu/ZuLuxer/releases) or [GitLab Releases](https://gitlab.com/rizkybayuu/ZuLuxer/-/releases).

#### 1. Windows (`Windows XP SP3+`)
1. Extract **`ZuLuxer-v0.1.3-windows-x86-32bit.zip`** into its own folder or directly into your *Zuma Deluxe* folder.
2. Run **`ZuLuxer.exe`** (`asInvoker`; UAC requested on demand for protected folders).
3. Select your *Zuma Deluxe* folder and your *Luxor* folder / `data.mjz`.
4. Choose resolution and optional sidecars, then click **Patch Zuma Deluxe**. Original files are backed up cleanly to `bak\`.
5. Launch `Zuma.exe`, verify all **18** modules in `zumadllchecker.dll`, and click **Run**.

#### 2. Linux (`x86_64` AppImage)
1. Extract and launch:
   ```bash
   tar -xzf ZuLuxer-v0.1.3-linux-x86_64-64bit.tar.gz
   chmod +x ZuLuxer.AppImage
   ./ZuLuxer.AppImage
   ```
2. Select your *Zuma Deluxe* Windows folder and your *Luxor* folder / `data.mjz`.
3. Click **Patch** (accept `pkexec`/`kdesu` only if patching a root-owned path) to deploy all 18 DLLs and build `libzuma_aot.so`. See [compat/linux/README.md](compat/linux/README.md).

#### 3. Android (`Android 8.0+ / API 26+`, Unified `arm64-v8a` + `x86_64`)
1. Copy your *Zuma Deluxe* folder and *Luxor* `data.mjz` to Android storage.
2. Extract **`ZuLuxer-v0.1.3-android-arm64-v8a_x86_64-64bit.zip`** and install **`ZuLuxer.apk`** (`com.rizkybayuu.zuluxer`).
3. Grant **All Files Access** (`MANAGE_EXTERNAL_STORAGE`), pick both folders, tap **Patch**, then tap **Launch Game** directly inside the unified app.

#### 4. macOS (`OS X 10.9+` Intel / `macOS 11.0+` Apple Silicon)
1. Extract **`ZuLuxer-v0.1.3-macos-<arch>-64bit.tar.gz`**.
2. Clear quarantine for the ad-hoc signed bundle if downloaded via a browser:
   ```bash
   xattr -dr com.apple.quarantine ZuLuxer.app
   ```
3. Launch `ZuLuxer.app`, pick your *Zuma Deluxe* folder and *Luxor* `data.mjz`, and patch. See [compat/macos/README.md](compat/macos/README.md).

#### 5. iOS & iPadOS (`13.0+`, `arm64` `.ipa`)
1. Download **`ZuLuxer-v0.1.3-ios-arm64-64bit.ipa`**.
2. Sideload and sign via **AltStore**, **SideStore**, **Sideloadly**, **TrollStore**, or **Xcode**.
3. Copy your *Zuma Deluxe* folder and `data.mjz` into the Files app, select them via the document picker inside ZuLuxer, patch, and play. See [compat/ios/README.md](compat/ios/README.md).

---

## Controls & Input Reference

- **Desktop (Windows / Linux / macOS)**: Standard mouse/keyboard controls; press **`F11`** or **`Alt+Enter`** to toggle borderless fullscreen.
- **Mobile (Android & iOS)**:
  - **1-finger tap**: Left-click / shoot (hover on press, left-click on short release).
  - **1-finger long-press (`420 ms`)** or **2-finger tap**: Right-click / swap color (no double-click spam after release).
  - **2-finger long-press**: Middle-click.
  - **Double-tap + drag**: Drag dialogs.
  - **2-finger swipe**: Scroll (`WM_MOUSEWHEEL`).
  - **Hardware OTG Mouse & Keyboard**: Custom 32-bit ARGB cursors, wheel, and `KEYCODE_BACK -> VK_ESCAPE` outside active gameplay.
- **Loading-Screen Tips (`zumapopup.dll`)**: Hover to pause the countdown bar, use `<` / `>` / `X` to browse or close tips, and tap `? TIPS` to reopen when hidden.

---

## Command-Line Interface (CLI)

### Windows (`ZuLuxer.exe --cli`)
```cmd
:: Patch with Luxor data.mjz at 640x480 or custom resolution
ZuLuxer.exe --cli --dir "C:\Games\Zuma Deluxe" --luxor-dir "C:\Games\Luxor" --res 640x480

:: Custom sidecar bitmask (hex)
ZuLuxer.exe --cli --dir "C:\Games\Zuma Deluxe" --luxor-dir "C:\Games\Luxor" --comp-mask <hex>

:: Restore original vanilla files from bak\
ZuLuxer.exe --cli --dir "C:\Games\Zuma Deluxe" --restore
```

### Linux (`ZuLuxer.AppImage`)
```bash
./ZuLuxer.AppImage patch "/path/to/Zuma Deluxe" --luxor-dir "/path/to/Luxor" --res 640x480
./ZuLuxer.AppImage restore "/path/to/Zuma Deluxe"
```

---

## Building from Source

### Windows (MinGW32 / CMake)
```bash
cmake -B build_win32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw32.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build_win32 --parallel
```
*(Or run `build_app_full.bat` with MinGW32 in `PATH` or `tools\w64devkit\bin\`.)*

### Linux (`x86_64` AppImage)
```bash
bash compat/linux/build_linux.sh --full --appimage --tarball
```

### macOS (`arm64` / `x86_64` / `universal`)
```bash
bash compat/macos/build_macos.sh --arm64
bash compat/macos/build_macos.sh --x86_64 --minos 10.9
bash compat/macos/build_macos.sh --universal
```

### iOS & iPadOS (`arm64`)
```bash
bash compat/ios/build_ios.sh --device
bash compat/ios/build_ios.sh --sim
```

### Android (`arm64-v8a` + `x86_64` Unified APK)
```bash
# PC cross-build (NDK r27c+ & SDK 35)
bash compat/android/build_android_pc.sh --full

# Or on-device Termux build
bash compat/android/build_android.sh
```

---

## Code Signing & GPG Verification

Windows Authenticode signing via [SignPath Foundation](https://signpath.org/) is **planned / pending re-application and is NOT yet active**. Releases are verified using **`SHA256SUMS.txt`**, **GPG2 detached signatures (`.asc` + release asset `KEYS.asc`)**, **Sigstore `cosign`** (Linux), **APK v2+v3** (Android), **ad-hoc `codesign`** (macOS), and **unsigned `.ipa`** (iOS). Full policy: [SECURITY.md](SECURITY.md) and [docs/SIGNING_AND_TRUST.md](docs/SIGNING_AND_TRUST.md).

- **GPG Signing Key Fingerprint:** `6CC86944895CFB3EFF3BE21553A09B141189CCAA`
- **Verify Release Checksums & Signature:**
  ```bash
  gpg --import KEYS.asc
  sha256sum -c SHA256SUMS.txt
  gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt
  ```

| Platform | Artifact / Package ID | Signature Authority & Scheme | Verification |
| :--- | :--- | :--- | :--- |
| **Windows** (`x86`, WinXP SP3+) | `ZuLuxer.exe` + 18 `modules\*.dll` | **SHA-256 + GPG2 (`.asc`)** *[Active]*; **SignPath Foundation** HSM Authenticode *[Planned / Pending Re-Application]* | `sha256sum -c SHA256SUMS.txt`<br>`gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt` |
| **Linux** (`x86_64`) | `ZuLuxer.AppImage`, `SHA256SUMS.txt` | **SHA-256**, **GPG2** (`.asc`), keyless **Sigstore `cosign`** (`.sigstore.json`) | `sha256sum -c SHA256SUMS.txt`<br>`gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt` |
| **Android** (`arm64-v8a` + `x86_64`) | `ZuLuxer.apk` (`com.rizkybayuu.zuluxer`) | **APK Signature Scheme v2 + v3** (`v1` JAR disabled) | **Signer DN:** `CN=Rizky Bayuu, OU=ZuCompleluxe, O=ZuCompleluxe, C=ID`<br>**SHA-256:** `2B:00:87:AF:6A:84:59:F2:CE:94:DB:34:8B:87:3E:05:BA:10:B5:E6:AE:AD:B2:CB:5F:A9:57:D3:61:85:41:73`<br>`apksigner verify --print-certs ZuLuxer.apk` |
| **macOS** (`arm64` / `x86_64`) | `ZuLuxer.app` | Ad-hoc / self-signed + **SHA-256 / GPG2 (`.asc`)** | `codesign --verify --deep --strict ZuLuxer.app` |
| **iOS & iPadOS** (`arm64`) | `ZuLuxer-v0.1.3-ios-arm64-64bit.ipa` | Unsigned sideloadable `.ipa` + **SHA-256 / GPG2 (`.asc`)** | `unzip -l ZuLuxer-v0.1.3-ios-arm64-64bit.ipa` |

---

## Troubleshooting & FAQ

- **Missing or skipped Luxor assets**: Ensure `--luxor-dir` points either directly to `data.mjz` or to the *Luxor* folder containing `data/data.mjz`.
- **Module Checker flags missing DLLs on older Android builds**: Upgrade to `ZuLuxer v0.1.3` (and `ZuLauncher v0.2.3+`) where all **18** modules (`zumaextraadv.dll`, `zumapopup.dll`) match PC exactly.
- **Permission denied when patching**: Accept the on-demand Windows UAC or Linux `pkexec`/`kdesu` prompt, or move the game folder to a user-writable directory.
- **macOS quarantine warning**: Run `xattr -dr com.apple.quarantine ZuLuxer.app`.
- **Developer Testing Mode (`DevTester`)**: Create an empty `zumatest.log` file in the game folder, launch, select `DevTester` in Change User, and delete `zumatest.log` to return to normal play.
- **Crash diagnostics**: Check `crash.txt` in the game folder and report issues on [GitHub Issues](https://github.com/rizkybayuu/ZuLuxer/issues) or [Discord](https://discord.gg/8cgTdExQUJ).

---

## Documentation

- [Sidecar DLL Overview & ImageBase Map](docs/sidecar_dll_overview.md)
- [Layout Specification](docs/layout_specification.md) | [ExtraVar & Skins Specification](docs/extravar_skins_specification.md) | [Blend Modes Specification](docs/blend_modes_specification.md)
- [Compatibility Architecture](compat/ARCHITECTURE.md)
- [Linux Port Guide](compat/linux/README.md)
- [macOS Native Shell](compat/macos/README.md)
- [iOS & iPadOS Native App](compat/ios/README.md)
- [Signing & Trust Guide](docs/SIGNING_AND_TRUST.md) | [Security & Code Signing Policy](SECURITY.md)

---

## Community & Related Projects

- **Discord Community:** [discord.gg/8cgTdExQUJ](https://discord.gg/8cgTdExQUJ)
- **ZuLauncher (Multi-Platform ModLoader):** [GitHub](https://github.com/rizkybayuu/ZuLauncher) | [GitLab](https://gitlab.com/rizkybayuu/ZuLauncher)
- **ZuCompleluxe (Full Edition, 24 DLLs):** [GitHub](https://github.com/rizkybayuu/ZuCompleluxe) | [GitLab](https://gitlab.com/rizkybayuu/ZuCompleluxe) | [Website](https://rizkybayuu.github.io/projects/ZuCompleluxe)
- **ZuCompleluxe Lite (20 DLLs, Zero WebP):** [GitHub](https://github.com/rizkybayuu/ZuCompleluxe-lite) | [GitLab](https://gitlab.com/rizkybayuu/ZuCompleluxe-lite)
- **ZuPather (Desktop Path & Layout Maker):** [GitHub](https://github.com/rizkybayuu/ZuPather) | [GitLab](https://gitlab.com/rizkybayuu/ZuPather) | [Website](https://rizkybayuu.github.io/projects/ZuPather)

---

## Credits

- **Rizky Bayuu** -- Project Lead, Software Developer, Reverse Engineer, Concept Designer & Level Designer
- **Alex Zuma** -- Level Designer
- **MumboJumbo, LLC** -- Original *Luxor* game & credits
- **PopCap Games, Inc.** -- Original *Zuma Deluxe* game & credits

---

## License

Licensed under the **GNU General Public License v3.0 (GPLv3)** with Section 7 Non-Commercial Runtime Interoperability Exception. See [LICENSE.md](LICENSE.md).
