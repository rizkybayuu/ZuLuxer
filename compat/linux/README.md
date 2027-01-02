# Linux Native `x86_64` Runtime & `.AppImage` (`compat/linux/`)

Zero Wine, zero Box64, zero runtime JIT (`0 RWX`) compatibility layer running retail 32-bit x86 *Zuma Deluxe* (`Zuma.exe`) plus *Luxor* (`data.mjz`) and all **18 `ZuLuxer` sidecar DLLs** natively on Linux `x86_64`.

## Architecture
- **Desktop GUI (`zucompleluxe-gui` / `ZuLuxer.AppImage`, `zuma_linux_gui.c`)**:
  - Default entry point when double-clicking `ZuLuxer.AppImage` (`780x756` stacked `< 1040px` / side-by-side `>= 1040px`, window title `"ZuLuxer"`, **18** sidecars, zero WebP modules). Renders the shared `nicbarker/clay` UI over SDL2 + OpenGL ES 2.0 / GL 2.1 with dual *Zuma Deluxe* and *Luxor* (`data.mjz`) folder pickers, Light/Dark/System themes, customizable `App Name:`, inline `W x H` & component toggles, About dialog, Preferences, Presets, Diagnostic Console, on-demand Auto-Root (`pkexec` / `kdesu`), one-click **Patch**, **Restore Original**, **Launch Game** / **Quit Game**, and `.desktop` launcher creation.
- **Pre-Launch Module & Dependency Checker (`zuma_linux_checker_ui.c`)**:
  - Fixed `656x616` window titled `"ZuLuxer v0.1.3 - Module & Dependency Checker"` displaying PE version metadata, resolution/aspect ratio, `Developer: Rizky Bayuu` with clickable GitHub & GitLab vector icons, and interactive `[Sidecars]` toggles for all **18** modules (`zumaluxorport.dll`, `zumaextraadv.dll`, `zumapopup.dll`, etc.).
- **Standalone Game `.AppImage` Builder (`zc_zuma_appimage_builder.c`) & CLI Patcher (`zuma_linux_patcher.c`)**:
  - Dynamically patches *Zuma Deluxe* in pure C, synthesizes Luxor assets from `data.mjz` (`zl_luxor_synth.c`), preserves non-destructive `bak/` restore state, compiles `Zuma.exe` into a W^X ELF64 shared library (`libzuma_aot.so`, `ZC_AOT_BUNDLE_VERSION = 7`), extracts `RT_ICON`, and packages a standalone `<App Name>.AppImage` inside the game folder.
- **Runner (`zucompleluxe-runner`, `zuma_linux_runner.c`)**:
  - Loads `libzuma_aot.so` + Win32/DirectDraw/DirectSound/BASS shim (`compat/native_runtime/`), presents frames via hardware-accelerated SDL2 (`SDL_PIXELFORMAT_ABGR8888`, resizable aspect-preserved letterboxing + `F11` / `Alt+Enter` fullscreen), syncs 32-bit ARGB custom cursors, maps input, and supports `--headless-frames N --dump-ppm`.
- **Audio (`zc_audio_sdl2.c`)**:
  - 8-slot `.mo3` tracker playback via runtime `dlopen("libopenmpt.so.0")` + 256-voice interpolated DirectSound stereo SFX mixer outputting float32 audio through SDL2 Audio.

## Prerequisites

### Void Linux (`x86_64` glibc)
```bash
sudo xbps-install -S gcc cmake pkg-config SDL2-devel freetype-devel MesaLib-devel libjpeg-turbo-devel libpng-devel giflib-devel zlib-devel libopenmpt squashfs-tools
```

### Debian / Ubuntu (`x86_64`)
```bash
sudo apt install build-essential cmake pkg-config libsdl2-dev libfreetype-dev libgles-dev libjpeg-dev libpng-dev libgif-dev zlib1g-dev libopenmpt0 squashfs-tools
```

## Build & `.AppImage` Usage
```bash
# Build ZuLuxer.AppImage & tarball
bash compat/linux/build_linux.sh --full --appimage --tarball

# Launch Desktop GUI
./compat/linux/build/ZuLuxer.AppImage

# Run without FUSE installed (e.g., containers / WSL 2)
./compat/linux/build/ZuLuxer.AppImage --appimage-extract-and-run --version

# CLI Patch + Luxor synthesis + AOT ELF64
./compat/linux/build/ZuLuxer.AppImage patch ~/Games/ZumaDeluxe --luxor-dir ~/Games/Luxor --res 640x480

# Restore clean original game from bak/
./compat/linux/build/ZuLuxer.AppImage restore ~/Games/ZumaDeluxe
```

See [docs/LINUX_COMPAT_BLUEPRINT_AND_HANDOFF.md](../../docs/LINUX_COMPAT_BLUEPRINT_AND_HANDOFF.md) for architecture notes and live testing checklists.
