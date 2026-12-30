# Sidecar DLL Overview (ZuLuxer)

ZuLuxer injects **18 modular sidecar DLLs** into *Zuma Deluxe* (v1.0.0.1) at runtime. Modules are stored in `modules/` and loaded via the dynamic runtime loader stub (`.zldr` in `.zdata`).

> [!NOTE]
> Compiled `modules/` binaries are excluded from version control. Unlike ZuCompleluxe (`24 Full / 20 Lite`), ZuLuxer intentionally omits the WebP/Overlay/Transition, Extra-Curve, Color-Ramp, and Achievement sidecars (`zumawebploader.dll`, `zumawebpplayer.dll`, `zumaoverlay.dll`, `zumatransition.dll`, `zumaextracurve.dll`, `zumacolorramp.dll`, `zumaachievement.dll`) and adds **`zumaluxorport.dll`** for Luxor-style gameplay mechanics.

---

## Sidecar DLL Table (18 Modules)

| DLL | Source | ImageBase | PE Section / Hook | Key Exports | Purpose |
|---|---|---|---|---|---|
| `zumadllchecker.dll` | `src/zumadllchecker.dll.c` | `0x61400000` | `.zdata` (`.zldr`) | `ZDC_RunChecker`, `ZDC_IsModuleEnabled` | Mandatory pre-launch diagnostic dialog inspecting `modules/`, target resolution, and interactive `[Sidecars]` toggles before launching *Zuma Deluxe*. |
| `zumaluxorport.dll` | `src/zumaluxorport.c`, `.def` | `0x67000000` | `.zdata` (`.zldr`), AOB Hooks | `ZLP_IsActive`, `ZLP_DrawDeferredHoleCovers` | Luxor gameplay port driver (`HoleMgr::PlaceHole` post-prologue VC70 body hook, deferred hole-cover pyramid cutout rendering, and Luxor-specific mechanics). |
| `zumaextraadv.dll` | `src/zumaextraadv.c`, `.def` | `0x65800000` | `.zdata` (`.zldr`), AOB Hooks | `ZEA_IsActive`, `ZEA_GetExtraCount`, `ZEA_GetActiveIndex`, `ZEA_GetActiveAdventureId`, `ZEA_GetActiveAdventureName`, `ZEA_GetActiveAdventureVar`, `ZEA_SelectAdventure` | Multi-`<StageProgression>` Extra Adventure engine (e.g. Spiral Edition) with native `mStages` vector swap and per-profile isolation (`userdata/extraadv.ini`, `userdata/adv_<id>_<uid>.sav`, `adventure_<id>` high scores). |
| `zumapopup.dll` | `src/zumapopup.c`, `.def` | `0x67400000` | `.zdata` (`.zldr`), AOB Hooks | `ZPP_IsActive` | Pure-retail loading-screen tips popup (`dialogbox` 3x3 tiling, auto-bounds 3-state `DialogButton` slicing with optical centering preserving compact `27px` ZuLuxer cartouche borders, uniform 11x11 procedural `<`/`>`/`X` symbols, mutually exclusive top-right `? TIPS` pill). Driven by `<LoadingPopup>` in `properties/layout.xml` and `properties/popuptips.txt`. |
| `zumaextracolor.dll` | `src/zumaextracolor.dll.c` | `0x63c00000` | `.zcol`, `.zdata` | `ZEC_ExtractAll`, `ZEC_GetBallImage`, `ZEC_ApplyColors`, `ZEC_NumColors` | 12-ball color pipeline engine (Orange, Navy, Cyan, Black, Cream, Brown plus vanilla 6 colors). |
| `zumacustommap.dll` | `src/zumacustommap.dll.c` | `0x65400000` | `.zcm`, `.zdata` | `zcm_AdjustCount`, `zcm_PickGauntletLevel`, `zcm_PickRandomLevel`, `zcm_GetSrcId` | Gauntlet custom map extender beyond the vanilla map roster. |
| `zumacplxcredit.dll` | `src/zumacplxcredit.dll.c` | `0x62800000` | `.zcc`, `.zdata` | `ZCC_GetCreditsTable`, `ZCC_PreDrawCreditLine`, `ZCC_OnMouseDown` | Standalone developer credits mod with interactive links preserving `__thiscall` registers across Cave C. |
| `zumatestingkit.dll` | `src/zumatestingkit.dll.c` | `0x63000000` | `.ztk`, `.zdata` | `ZTK_IsActive`, `ZTK_OnUserDialogInit`, `ZTK_CheckStageUnlock`, `ZTK_DrawHelpScreen` | Developer Testing Kit & opt-in `zumatest.log` DevTester helpers. |
| `zumapriority.dll` | `src/zumapriority.c`, `.h`, `.def` | `0x66000000` | `.zprio`, `.zdata` | `ZPR_IsActive`, `ZPR_Init`, `ZPR_DrawHigh`, `ZPR_DrawLow`, `ZPR_DrawBake`, `ZPR_DrawLayerBalls` | Priority `0..20` depth layer & Earthquake Bake engine. |
| `zumablends.dll` | `src/zumablends.c`, `.h`, `.def` | `0x65c00000` | `.zprio`, `.zdata` | `ZBL_IsActive`, `ZBL_Init`, `ZBL_ParseBlendName`, `ZBL_HwBlendHook`, `ZBL_DrawNode`, `ZBL_BlendImage` | Standalone **33 Affinity blend modes** compositor (D3D7 GPU + SSE2 SIMD + exact 32-bit `Lock/Unlock`). See `docs/blend_modes_specification.md`. |
| `zumapathattr.dll` | `src/zumapathattr.dll.c`, `.def` | `0x64c00000` | `.zdata` (`.zldr`) | `ZPA_IsActive`, `ZTP_IsActive` | Curve v1 / `ZPV1` portal teleportation driver plus zero-overhead cached empty/OOB guards on `WayPointMgr::{CalcPerp,CalcAvgRotation,GetPerp,GetRotation}` (`0x004074B4` crash fix). |
| `zumaextraoption.dll` | `src/zumaextraoption.c`, `.h`, `.def` | `0x63400000` | `.zdata` (`.zldr`), AOB Hooks | `ZEO_IsActive`, `ZEO_IsVisual3DEnabled`, `ZEO_BlitterDetours` | Adaptive `"3-D Visual Acceleration"` SSE2/scalar 2x2 bilinear `BltRotated` / `StretchBlt` renderer and extended `OptionsDialog`. |
| `zumacolorblind.dll` | `src/zumacolorblind.c`, `.h`, `.def` | `0x62400000` | `.zdata` (`.zldr`), AOB Hooks | `ZCB_IsActive`, `ZCB_SetEnabled` | High-contrast glowing symbol overlay across balls, bullets, powerups, and dots. |
| `zumaerrorreport.dll` | `src/zumaerrorreport.c`, `.h`, `.def` | `0x65000000` | `.zdata` (`.zldr`), SEH | `ZER_Install` | Hybrid Clay SEH Crash & Error Reporter dialog replacing vanilla Win32 crash boxes. |
| `zumaextraskin.dll` | `src/zumaextraskin.c`, `.h`, `.def` | `0x66800000` | `.zdata` (`.zldr`), AOB Hooks | `ZEV_IsActive`, `ZEV_MatchWhenForActiveLevel`, `ZEV_GetCurveOverride`, `ZEV_GetSkullRotOverride`, `ZEV_GetDirOverride`, `ZEV_GetDispNameOverride` | Parameterized level variants (`<Variant>`, `<SkinSwitcher>`, `when="..."`, per-profile `userdata/variants.ini`). |
| `zumacustompath.dll` | `src/zumacustompath.c`, `.h`, `.def` | `0x62c00000` | `.zdata` (`.zldr`), AOB Hook | `ZCP_IsActive` | Relative (`./`, `../`), root-anchored (`/`, `@/`), and `dir="..."` level asset path resolver. |
| `zumadisplay.dll` | `src/zumadisplay.dll.c` | `0x61000000` | `.zdata` (`.zldr`) | `ZDISP_IsActive`, `ZDISP_OnDDInit`, `ZDISP_OnDrawScreen`, `ZDISP_ScreenToGameCoords` | Windowed DirectDraw driver (`DDSCL_NORMAL`), F11/Alt+Enter borderless fullscreen, ARGB cursors, and coordinate remapping. |
| `zumareshandler.dll` | `src/zumareshandler.dll.c` | `0x61c00000` | `.zres` (`[RX]`), `.zdata` (`[RW]`) | `ZRH_IsActive`, `ZRH_AdvTemplesX`, `ZRH_AdvTemplesY`, `ZRC_IsActive` | Dynamic viewport scaling, `layout.xml` element projection (including InGameHUD `menu`/`stage`/`score` positioning), native-alpha mask suppression, and `imagescustomres/` routing. |

---

## Architecture Notes

### Shared Dynamic Hook Helper (`src/zuma_hook_util.h`)
All sidecars share `src/zuma_hook_util.h` for 100% dynamic AOB scanning (zero hardcoded virtual addresses) and `zhu_find_pattern_on_disk()` trampoline chaining across independent modules.

### Compiler Support
- Primary: **MinGW32 GCC** (`i686-w64-mingw32-gcc -m32 -O2 -mno-sse -mno-sse2 -mstackrealign -s -shared -static`)
- Fallback: **Zig CC** (`python -m ziglang cc -target x86-windows-gnu -O2 -s -shared`)
