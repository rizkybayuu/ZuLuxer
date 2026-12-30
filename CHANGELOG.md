# Changelog

All notable changes to the **ZuLuxer** standalone patcher and cross-platform native runtime (*Zuma Deluxe* to *Zuma Luxor Enhanced*, forked from `ZuCompleluxe`) will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [v0.1.3] - 2026-12-30

### Added
- **Sidecar #18 - Loading-Screen Tips Popup (`zumapopup.dll`)**:
  - Added the 9-slice loading-screen tips popup with delayed appearance, randomized tips, hover-pause, `<` / `>` / `X` controls, gold countdown timer bar, collapsible `? TIPS` Cancun pill on 4:3 screens, and `<LoadingPopup>` configuration in `assets/properties/layout.xml`.
  - Automatic sprite visual-bounds detection (`detect_btn_visual_bounds`) detects compact Luxor buttons (`vis_h=27 <= 34`) and renders them as an unchopped 1-band horizontal 3-slice with optical centering (zero vertical cliff or clipped bottom border).
- **Android & iOS Synchronous Native Crash Catcher & Error Report UI (`zuma_runner_jni.c`, `zc_win32_native.{h,c}`, `zc_ios_glview.m`)**:
  - Added ART `libsigchain`-safe `SIGSEGV`/`SIGBUS`/`SIGFPE`/`SIGILL` handlers on Android emulator and worker threads, capturing live ARM64 AOT guest registers + faulting module RVA, writing `crash.txt`, and triggering `showErrorReportDialog`.
  - Added pure-POSIX synchronous fault capture (`SIGSEGV`/`SIGBUS`/`SIGFPE`/`SIGILL` + `sigaltstack` + `sigsetjmp`) and native `UIAlertController` crash dialog (with Copy Crash Log) on iOS (`zc_ios_glview.m`).
- **Android ADPF Performance Hinting (`zuma_runner_jni.c`)**:
  - Dynamically integrates `APerformanceHintManager` (`libandroid.so`, API 33+, `16.67 ms` target) for consistent 60 FPS scheduling.
- **Documentation (`docs/sidecar_dll_overview.md`)**:
  - Updated full `18`-module `ZuLuxer` architecture table with `ImageBase` map including `zumaluxorport.dll`, `zumaextraadv.dll`, and `zumapopup.dll`.

### Changed
- **ARM64 / Native Runtime Performance Overhaul (`ZC_AOT_BUNDLE_VERSION = 7`)**:
  - Separated all `18` sidecar preferred `ImageBase` addresses (`0` overlaps), extended `zc_aot_compiler.c` (`.reloc` auto-seeding, `0x53`/`0x52` prologues, `8B 41` thunks, post-trampoline resumes), and added ARM64 `0xF7 /4,/5,/6,/7` (`MUL`/`IMUL`/`DIV`/`IDIV`) + x86_64 `0xF7 /4,/5` emitters.
  - Added `DDImage` (`va_dd_img_vt`) acceleration in `MemoryImage::Blt`/`FillRect`/`StretchBlt`/`BltRotated` (eliminating ~192M guest instructions per level startup/outro), native ARM64 `hook_BgStars_UpdateLoop`, ARM64 NEON `pal8` `NormalBlt`/`StretchBlt`/`axis0` `BltRotated` + shadow darkening, GLES `.bgr` shader swizzle + double-buffered framebuffer swap, and `zumapathattr.dll` pointer caching + fast early-returns (sustained locked `~60 FPS` on Android ARM64).

### Fixed
- **Pyramid Danger/Eat Flash Crash (`zumaluxorport.dll`, `SIGSEGV` @ `0x00447850`)**:
  - Replaced fragile hardcoded `e8_targets[3..6]` indexing in `zlp_decode_holemgr_draw()` (which shifted by 1 when `.zcm`/`.zres` code-caves patched `HoleMgr::Draw` at `0x00407290`, causing `fn_color_ctor` to invoke `Graphics::SetColor` with integer `flash` as a pointer) with bytecode signature classification for `SetDrawMode`, `SetColorizeImages`, `Color::Color`, `SetColor`, and `DrawAnimBg`, plus direct `Color` buffer initialization in `ZLP_DrawDeferredHoleCovers()`.
- **Pyramid Cutout Preservation During Level Outro (`zumaluxorport.dll`)**:
  - Hooked `HoleMgr::Draw` to re-draw priority `1..9` foreground cutouts via `ZPR_DrawOverlaysRange` during non-playing states (Win/Outro, Pause, Transitions) and hooked `HoleMgr::PlaceHole` (`0x00402860`) for directional multi-curve bitmasks with zero warnings.
- **Dialog Header Font Corruption (`zl_luxor_synth.c`)**:
  - Added `zl_load_deployed_font_src()` so Luxor gradient font synthesis reads deployed base font assets cleanly without corrupting dialog header glyphs.
- **`InGameHUD` Top-Bar Alignment (`assets/properties/layout.xml`)**:
  - Centered `StageName` (`y=23`), `ScoreText` (`y=25`), and `MenuBtn` (`y=5`) cleanly inside the 480p blue HUD ribbon (`y=5..30`).
- **`WayPointMgr::CalcPerp` Crash Guard (`0x004074B4`, `zumapathattr.dll`)**: Added empty/OOB guards across `CalcPerp`, `CalcAvgRotation`, `GetPerp`, and `GetRot`.
- **Android Module Checker Parity**: Fixed mismatched/false-missing DLL detection on Android by aligning the `18`-module `ZuLuxer` checker list (`zumaextraadv.dll`, `zumapopup.dll`) identically with PC.
- **Android & iOS Screen Recording, Discord Streaming, Game Mode & Touch Input**: Unified streaming stability, Game Mode, unblocked top-edge buttons (`WindowInsetsController` + `SHORT_EDGES` + `KEYCODE_BACK -> VK_ESCAPE`), and hover-on-press / release-on-tap + 420 ms long-press right-click touch controls.

## [v0.1.2] - 2026-12-29

### Fixed
- Android & cross-platform SAF file/folder pickers and native save export (`ACTION_CREATE_DOCUMENT`, `NSSavePanel`, iOS document export).
- In-process `ZuLuxer` Android/iOS installation support and standalone `ZuLuxer` Luxor folder/`data.mjz` picker.
- Explicit desktop-only notice for `ZuPather` on Android/iOS (requires Windows, Linux, or macOS).
- Lowered Intel `x86_64` macOS minimum deployment target from `10.14` to **`10.9 Mavericks`** (`mach_absolute_time` / `gettimeofday` replacing macOS 10.12 `clock_gettime`; `--minos` flag + `sdl2-compat` classic SDL2 warning).
- Added 2-finger vertical swipe scroll (`WM_MOUSEWHEEL`), hardware `ACTION_SCROLL`, and uniform physical keyboard nav/editing keys on Android & iOS.
- Added XP-safe TLS bypass `ZRH_PushBypassImagesRedirect`/`ZRH_PopBypassImagesRedirect` (`zumareshandler.dll`) and switched `zumatestingkit.dll` donor loads to `zas_call_orig_or_webp_base()`.
- Fixed missing coin-shattering and foreground sparkles (`prio=5`) in `zumapriority.dll`: removed per-frame `ClearExtSparkles()` from `ClearExtDrawer()`, moved cleanup to `ZPR_OnLoadBegin()` / `ZPR_OnHoleMgrDestroy()`, and raised extended sparkle interception from `prio >= 5` to `prio >= 6`.
- Fixed multi-edition VC80 (`PopCap 1.1` & `Steam PopCapLoader`) hooks in `zumaextraadv.dll` (`.zdata` `'ZRES'` `Graphics::FillRect`, silenced spurious VC80 `std::string::assign` error, and `0x610 + zuma_abi_app_bias()` for `HighScoreMgr::GetHighScores` / `AddHighScore`).
- Fixed `zumaluxorport.dll` VC80 (`PopCap 1.1` & `Steam`) AOBs and offsets: `HoleMgr::DrawHole`, `HoleMgr::Draw` (with automatic `SetDrawMode` vs `SetColorizeImages` detection), `HoleMgr::PlaceHole`, `CurveMgr::DoPathSparkles`, and `zuma_abi_widget_bias()` (`+0x30`) for `board->mSparkleMgr` / `board->mSoundMgr`.
- Fixed Full-Game `images/` and `imagescustomres/` coexistence (`src/app/zc_resource.c`): stopped moving vanilla `images/` assets to `bak/images/` when deploying `imagescustomres/` overrides so disabling `zumareshandler.dll` never loses vanilla assets.
- Hardened `zumareshandler.dll`: added cross-extension shadowing guard (`zrh_has_customres_sibling_ext`) and opaque `imagescustomres/<stem>.webp` legacy alpha-mask suppression (`zrh_should_suppress_legacy_mask`) so vanilla `images/LoaderBar.gif` and `images/_mmscreen.gif` cannot override or corrupt HD `imagescustomres/` assets.
- Hardened `zumadisplay.dll`: added VC70 `Board::Pause` underflow clamp (`0x403fe0`) preventing stuck pause unable to continue, replaced global `g_pfnOrigWndProc` with a 16-slot per-HWND subclass table eliminating WndProc recursion/stack overflow on Fullscreen toggle, and added `SyncActiveDimensions()` when `zumareshandler.dll=0`.

## [v0.1.1] - 2026-12-29

### Fixed
- **`zumaextraadv.dll` `Sexy::Font` Vtable Fix (`src/zumaextraadv.c`)**: Fixed `font_ascent()` (`vt[0x00]` -> `vt[0x04]`, `Font::GetAscent()`) and `font_height()` (`vt[0x04]` -> `vt[0x10]`, `Font::GetHeight()`), preventing `FONT_DIALOG` destruction, missing **Normal** / **Spiral Edition** Adventure Mode labels, and `R6025` crashes.
- **Branding & Issue URL Cleanup (`src/zumaerrorreport.c`, `compat/linux/zuma_linux_error_ui.c`, `compat/android/runner/java/com/rizkybayuu/zumadeluxe/ZumaRunnerActivity.java`)**: Replaced remaining `ZuCompleluxe` labels and GitHub/GitLab issue URLs with `ZuLuxer` across Windows, Linux/macOS, and Android, plus fixed Windows 11 `0x800736B1` SxS manifests (`res/app*.manifest`).
- **CI/CD Speedup & Windows Artifact Upload (`.github/workflows/ci.yml`)**: Switched macOS/iOS runners to `macos-26` (`timeout-minutes: 30`), added `concurrency` cancellation, Homebrew caching, and uploaded `ZuLuxer.exe` as `ZuLuxer-MinGW-x86`.

## [v0.1.0.1] - 2026-12-29

### Fixed
- **`zumaextraadv.dll` Adventure Mode Dialog Font Destruction & `R6025` Crash (`src/zumaextraadv.c`)**:
  - Corrected `Sexy::ImageFont` vtable offsets in `font_ascent()` (`vt[0x00]` → `vt[0x04]`, `Font::GetAscent()`) and `font_height()` (`vt[0x04]` → `vt[0x10]`, `Font::GetHeight()`).
  - Previously, calling `vt[0x00]` invoked `ImageFont::~ImageFont` directly on `FONT_DIALOG` during dialog rendering, hiding the **Normal** / **Spiral Edition** labels and causing a fatal `R6025 - pure virtual function call` crash on dismiss.

## [0.1] - 2026-12-28

### Added
- **Unified Patch Button & Direct `data.mjz` Input (`compat/android/patcher/jni/zc_patcher_clay_app.c`, `src/app/zl_luxor_synth.c`)**:
  - Standardized the patch action button label to `"Patch Zuma Deluxe"` (matching `ZuCompleluxe`) and updated `zl_mjz_open()` to accept a direct `data.mjz` file path, `<dir>/data/data.mjz`, or a Luxor root folder for seamless `ZuLauncher` integration.
- **Adaptive `zumaextraadv.dll` Mode Picker & Direct KERNEL32 File Fallbacks (`src/zumaextraadv.c`)**:
  - Supports direct `GetFileSize`/`ReadFile`/`SetFilePointer`/`CloseHandle` fallbacks, hooks `GetFileType` (`FILE_TYPE_DISK`), scans all `KERNEL32.DLL` IAT descriptors, centers button text vertically, and packs mode buttons using adaptive flow-wrap rows (`pack_adaptive_rows`).
- **Standalone `ZuLuxer` Patcher & Cross-Platform Native Runtime (`CMakeLists.txt`, `res/zuluxer.rc`, `res/app.manifest`, `src/app/`, `compat/linux/`, `compat/android/`, `compat/macos/`, `compat/ios/`, `compat/native_runtime/`, `compat/common/`, `.github/workflows/ci.yml`)**:
  - Dedicated `640x480` *Zuma Deluxe* + *Luxor* (`data/data.mjz`) patcher forked from `ZuCompleluxe` (synced through `v0.9`), with streamlined Patch-Only UI (redundant Full-Game, custom-resolution, sphere selector, and Animated WebP controls removed).
  - **Windows XP SP3+ (`ZuLuxer.exe`)**: Zero-overlay PE `.rsrc` packaging embedding all `17` packed `.zdll` sidecars and `118` game assets (including pure-delta `properties/resources_extra.xml`, `levels/`, `fonts/`, `images/`, excluding `properties/layout.xml` and `images/_ba*Symbol.jpg`) under `RCDATA 3000+` (`.build/zl_assets.rc` and `.build/zl_assets.inc`) with non-destructive `bak/` backup (skipping prior manifest-deployed non-vanilla files) and `.zl_deployed_manifest.txt` tracking, plus `STBI_NO_THREAD_LOCALS` in `zl_luxor_synth.c` to eliminate `libwinpthread` TLS imports (`___emutls_get_address`).
  - **Linux `x86_64` (`ZuLuxer.AppImage`) & Android (`arm64-v8a` + `x86_64` Unified Single-APK)**: Native patch-time AOT ELF64 runtime with SDL2/GLES2 rendering and OpenMPT audio.
  - **Native macOS (`compat/macos/`)**: Objective-C Cocoa desktop bridge (`zc_macos_bridge.{h,m}` with `NSOpenPanel`, `NSWorkspace`, dark mode detection for macOS 10.14+, and `~/Library/` resolvers), lightweight `<AppName>.app` launcher builder (`zc_macos_app_builder.{h,c}`), Mach-O/Universal auto-updater (`zc_macos_updater.{h,c}`), and `CMakeLists.txt`, `build_macos.sh`, `Info.plist.in` (`LSMinimumSystemVersion 10.14`), and `Entitlements.plist` for `arm64`, `x86_64`, and Universal `.app` / `.tar.gz` packaging (`x86_64` tarball live-verified on macOS 10.14 Mojave and macOS 14 Sonoma).
  - **Native iOS / iPadOS (`compat/ios/`)**: Unified UIKit OpenGL ES 2.0 single-app shell (`main.m`, `zc_ios_appdelegate.{h,m}`, `zc_ios_glview.{h,m}`), CoreAudio `AudioQueue` mixer (`zc_ios_audio.{h,c}`), `UIDocumentPickerViewController` security-scoped bookmarks, Files app integration, and `CMakeLists.txt`, `build_ios.sh`, and `Info.plist.in` (iOS 13.0+, `--device` `.ipa` and `--sim` Simulator `.app`).
  - **Cross-Platform Runtime & Apple CI (`.github/workflows/ci.yml`, `compat/native_runtime/`, `compat/common/`, `compat/android/patcher/jni/zc_clay_gles.{h,c}`)**: `zc_edition_caps.h` macOS/iOS identifiers, `_NSGetExecutablePath` in `zc_platform.h`, Apple `MAP_JIT`/`pthread_jit_write_protect_np` and `CS_DEBUGGED` Zero-JIT fallback in `zc_aot_loader.c` and `zc_native_runner.c`, worker-thread `sigaltstack`/`sigsetjmp` fault capture (`zc_win32_native_try_worker_fault`), extended `msvcrt` math shims, `KERNEL32.DLL!MoveFileA`/`MoveFileExA` shims in `zc_win32_native.c`, `MAP_ANONYMOUS`/`MAP_NORESERVE` guards in `zc_native_cpu.c`, `.dylib`/static symbol fallbacks for `libjpeg`/`libpng`/`libopenmpt`, `#ifdef GL_ES` / OpenGL 2.1 Compatibility guards, and `build-macos`/`build-ios` CI workflow jobs paired with uploaded Win32 sidecar artifacts from `build-and-verify`.
- **Curated 17-Sidecar Engine & 7-Color Luxor Pipeline (`src/zumadllchecker.dll.c`, `src/zumaextracolor.dll.c`, `src/zumacolorblind.c`, `src/zumaextraoption.c`, `src/zumaextraskin.c`, `src/zumaextraadv.{h,c,def}`, `src/zumacustommap.dll.c`, `src/zumapriority.{h,c}`, `src/zuma_res_merger.h`, `src/zuma_alg_synth.h`, `src/app/zc_proc_assets.c`, `src/*.c`)**:
  - Bundles `17` sidecars: `zumadllchecker.dll`, `zumaextracolor.dll`, `zumacustommap.dll` (dynamic `CUSTOM MAP`, `CUSTOM SKIN`, and `CUSTOM MAP & SKIN` Gauntlet tags via `ZEV_IsVariantCustom` / `ZEV_IsPracticeSkinCustom`), `zumacplxcredit.dll`, `zumatestingkit.dll`, `zumadisplay.dll`, `zumareshandler.dll`, `zumapriority.dll`, `zumablends.dll`, `zumapathattr.dll`, `zumaextraoption.dll` (Animated WebP removed), `zumacolorblind.dll`, `zumaerrorreport.dll`, `zumaextraskin.dll`, `zumacustompath.dll`, `zumaluxorport.dll`, and `zumaextraadv.dll`.
  - Separates `baDotz.gif` (6 base dots) from pure-delta `baDotz_extra.gif` (`15x15` 1-col Black dot in `zl_luxor_synth.c`, `90x15` 6 extra cols in shared scalers), stitched dynamically in `zumaextracolor.dll` (`ImageLib::GetImage`), with recursion-safe `ImageLib::GetImage` fallback synthesis in `zumatestingkit.dll` (including `images/tut_mouse_r_` alpha for procedural `tut_mouse_m`) and `zumacolorblind.c`.
- **Extra Adventure Multi-`StageProgression` Engine (`src/zumaextraadv.{h,c,def}`, `src/zumaextraskin.c`, `assets/levels/levels.xml`)**:
  - Adds required Sidecar #17 `zumaextraadv.dll` (100% dynamic AOB/string-anchor & live widget vtable hooks, zero hardcoded VAs, VC70+VC80 compatible) supporting `<AdventureMode>` wrapper tags around `<StageProgression name="Normal">` + `<StageProgression2..12>` (up to `12` modes in a native `2 × N` grid picker with automatic fallback when absent or single-mode) and a KERNEL32 IAT virtual `levels/levels.xml` normalizer in RAM so `levels/levels.xml` holds both the official 22-map primary **Normal Adventure** (eliminating `[Custom Map]` tagging in Gauntlet) and secondary **`id="spiral"` Spiral Edition** (`25` Luxor skins).
  - Intercepts the `ADVENTURE` button on `MainMenu` to open a native **Adventure Mode** selection dialog with side-by-side **Normal** / **Spiral Edition** buttons above a full-width **Cancel** footer, rendered 1:1 with `IMAGE_DIALOG_BUTTON` and `FONT_DIALOG` to match native dialog buttons (hover/press states, hand cursor, click SFX), plus an uppercase active-mode badge (`SPIRAL EDITION`) under `IMAGE_ADVTITLE` on `AdventureScreen`.
  - Fully isolates Extra Adventure profile progression (`userdata/extraadv.ini`, skipping disk writes for `DevTester`), Continue savegames (`userdata/adv_<id>_<uid>.sav`), and high score categories (`adventure_<id>` in `userdata/highscores.dat`).
  - Configured for Luxor's 7-color palette (`6` vanilla + `BLACK` with `DIV7`), with pure-delta `properties/resources_extra.xml` runtime merging (`zuma_res_merger.h`) leaving Vanilla `properties/resources.xml` untouched, pure-RAM algorithmic fallback synthesis (`zuma_alg_synth.h`, heap-safe zero-`tanhf` `zc_proc_assets.c`) for missing black ball/dot/powerup images in Patch-Only mode, `color == 6 -> sheet_idx 9` colorblind symbol mapping in `zumacolorblind.c`, and `ZuLauncher` separation compatibility (`extras/patch/ZuLuxer` + `extras/mods/Zuma Luxor Enhanced`).
- **Pure-C `MJZ0` Reader & Procedural Luxor Asset Synthesizer (`src/app/zl_luxor_synth.{h,c}`, `compat/common/zc_android_image_scaler.c`)**:
  - Reads retail `<luxor_dir>/data/data.mjz` directly at patch time with non-destructive `bak/` backup and `.zl_deployed_manifest.txt` restore.
  - Synthesizes HUD (`menubar.png`, `menubutton.png`, `gauge.png`, `gaugegreen.png`, `toadlives.png`), 7-color 32-frame spheres + `coin.png` + 7-column `baDotz_extra.gif`, 7-color powerups and particles, 15 directional-mask 12-frame Luxor pyramid danger strips (`pitcover*.png` + `hole*.png`), dialogs/buttons/sliders/checkboxes/Help screens (`helpfront.png`, `helpback.png`), and gold pointer cursor.
  - Synthesizes 3 distinct NativeAlien display fonts (`nativealien48` gold/amber, `nativealienextended16` antique sandstone bronze, `nativealienextended18` carved silver/ivory-stone) plus 4 hue-safe Cancun UI fonts (`Cancun8/10/12/13`), extracts `38` Luxor `.ogg` SFX, and generates `music/zuma.mo3` (uncompressed IT 2.14 IMPM 8-subsong tracker built from `Giza-Music-*.ogg` and win/game-over jingles).
- **Luxor Pyramid Z-Order & Danger Sidecar (`src/zumaluxorport.{h,c,def}`, `src/zumapriority.{h,c}`)**:
  - 100% AOB-resolved VC70/VC80 sidecar reversing Ball-vs-Pitcover Z-order during `Board::DrawPlaying` and Skull Defeat (`State 6`) via `ZLP_DrawDeferredHoleCovers`.
  - Selects among 15 directional doorway masks (`B/L/R/T` bitmask), preserves smooth non-snapping residual angles across transitions and gameplay, and renders Luxor bonus scarab path trails (`Hook_CurveMgrDoPathSparkles`).
- **Luxor Level Pack, Egyptian `dispname`s, 25 Spiral Skins & `perm_thumbnails` (`assets/levels/`, `src/zumaextraskin.c`)**:
  - Configures `spiral` (`1-1`) with `25` Luxor skin variants (`spiral_v1..v25` + `_cutout_v1..v25`, `nefertari`..`set`) mapped across Stages `1-1`..`13-1` with live Gauntlet `mDisplayName` skin switching and per-variant `Board::CreateCachedThumbnail` caching.
  - Includes `9` remastered Luxor-themed level maps (`1-2` *Osprey Nepthy* `claw`, `1-3` *Riverbed Blossom* `riverbed`, `1-4` *Breath of the Underworld* `targetglyph`, `1-5` *Osiris Vortex* `Blackswirley`, `1-6` *Switchsanctum* `turnaround` + `_cutout.gif` + `turnaround.dat`, `1-7` *Long Cataracts* `longrange`, `2-1` *When Ra's Spirals Journey* `tiltspiral`, `2-2` *Ibis Slide* `underover`, `2-3` *Khufuschach* `warshak`), finalized Egyptian `dispname`s across all `22` maps (`2-5` *Oasis Pit* `snakepit` through `4-1` *Space of Set* `space`), and `40` engine-rendered `320x240` `assets/levels/perm_thumbnails/*.jpg`.
- **Custom Branding, Loading Screen & Extended Credits (`assets/images/`, `src/zumacplxcredit.dll.c`)**:
  - Adds transparent `zumaluxorlogo.png`, custom Egyptian `loadingscreen.jpg` and `LoaderBar.jpg`, and 66-entry Credits (`ZCC_CREDITS_TOTAL = 66`) featuring MumboJumbo `Luxor Credits` above `ZuLuxer Project`, centered `zumaluxorlogo.png`, and Rizky Bayuu / Alex Zuma credits.
