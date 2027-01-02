# macOS Native Shell (`compat/macos/`)

Native macOS desktop host for **ZuLuxer v0.1.3** (converting legal **Zuma Deluxe** + **Luxor** `data/data.mjz` into **Zuma Luxor Enhanced** at native `640x480`), reusing `compat/common/`, `compat/native_runtime/`, and shared Clay/SDL2/OpenGL UI modules.

## Supported OS Range & Stack
- **Architectures**: `arm64` (Apple Silicon), `x86_64` (Intel), or Universal (`arm64;x86_64`)
- **Minimum OS**:
  - **Intel `x86_64` / Universal**: **OS X 10.9 Mavericks** (`LSMinimumSystemVersion=10.9`)
  - **Apple Silicon `arm64`**: **macOS 11.0 Big Sur** (`LSMinimumSystemVersion=11.0`)
- **Window & Input**: SDL2 + Cocoa Objective-C bridge (`NSOpenPanel` for Zuma & Luxor folders, `NSWorkspace`, dark mode appearance detection)
- **Rendering**: Desktop OpenGL 2.1 Compatibility (shared shaders with `#ifdef GL_ES` precision guards)
- **Runtime / AOT**: W^X `.zcaot` raw bundles loaded via `MAP_JIT` (`pthread_jit_write_protect_np` on `arm64`, `sys_icache_invalidate`) with automatic `zc_x86_patch_exec.c` interpreter fallback
- **Audio**: SDL2 Audio + dynamic `libopenmpt` (`.mo3` BGM)
- **Sidecar Modules**: **18** ZuLuxer Win32 sidecar DLLs (includes `zumaluxorport.dll`, `zumaextraadv.dll`, `zumapopup.dll`, and 7-color `zumaextracolor.dll`; no WebP modules)
- **Packaging**: Self-contained `ZuLuxer.app` (zero PopCap/MumboJumbo copyrighted assets inside bundle)

## Build
```bash
# Install dependencies via Homebrew
brew install cmake pkg-config sdl2 freetype jpeg-turbo libpng giflib libopenmpt

# Build for current architecture
bash compat/macos/build_macos.sh --full

# Build Universal binary (Apple Silicon + Intel)
bash compat/macos/build_macos.sh --full --universal
```
