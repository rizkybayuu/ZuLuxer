#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include "zuma_abi.h"
#include "zuma_conf_path.h"
#include "zuma_hook_util.h"

/*
 * zumacplxcredit.dll - Exclusive Developer Credits Sidecar for ZuLuxer (Zuma Deluxe v1.0.0.1)
 *
 * Implements:
 * - Extended Credits table (66 entries total):
 *     0..37:  Original PopCap Zuma Deluxe credits
 *     38:     "Luxor Credits" (scaled NativeAlien48 font, 66.67% scale)
 *     39..55: MumboJumbo, LLC Luxor (2005) creator credits
 *     56:     "ZuLuxer Project" (scaled NativeAlien48 font, 66.67% scale)
 *     57:     images/zumaluxorlogo.png (centered transparent logo banner)
 *     58..62: Project Lead / Software Developer / Reverse Engineer / Concept Designer -> Rizky Bayuu
 *     63..65: Level Designer -> Rizky Bayuu, Alex Zuma
 * - Dynamic symbol resolution via .zdata configuration (zero hardcoded addresses)
 */

#define EXPORT __declspec(dllexport)

#define ZCC_LOGO_SENTINEL "__ZULUXER_LOGO__"

/* Logging to zumatest.log if present in game directory */
static void logf_(const char *fmt, ...)
{
    char gdir[MAX_PATH] = {0};
    char logpath[MAX_PATH] = {0};
    zuma_get_game_dir(gdir, MAX_PATH);
    FILE *f = NULL;
    if (gdir[0] && strlen(gdir) + 16 < MAX_PATH) {
        snprintf(logpath, sizeof(logpath), "%s\\zumatest.log", gdir);
        if (GetFileAttributesA(logpath) != INVALID_FILE_ATTRIBUTES) f = fopen(logpath, "a");
    }
    if (!f && GetFileAttributesA("zumatest.log") != INVALID_FILE_ATTRIBUTES) {
        f = fopen("zumatest.log", "a");
    }
    if (!f) return;
    fprintf(f, "[%8lu][ZCC] ", (unsigned long)GetTickCount());
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f);
    fflush(f);
    fclose(f);
}

/* VEH crash catcher */
static LONG CALLBACK veh_(PEXCEPTION_POINTERS ep)
{
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code != 0xC0000005 && code != 0xC000001D && code != 0xC0000094 && code != 0xC00000FD &&
        code != 0xC0000096 && code != 0xC0000374 && code != 0xC0000409) return EXCEPTION_CONTINUE_SEARCH;
    MEMORY_BASIC_INFORMATION mbi;
    void *addr = ep->ExceptionRecord->ExceptionAddress;
    if (!VirtualQuery(addr, &mbi, sizeof mbi)) return EXCEPTION_CONTINUE_SEARCH;
    extern IMAGE_DOS_HEADER __ImageBase;
    HMODULE self = (HMODULE)&__ImageBase, exe = GetModuleHandleA(NULL);
    if (mbi.AllocationBase != (void *)self && mbi.AllocationBase != (void *)exe) return EXCEPTION_CONTINUE_SEARCH;

    /* Safe Guard: DirectDraw 2D software blitter overflow pass-through to Master ZRES Guard */
    if (code == 0xC0000005) {
        uintptr_t uaddr = (uintptr_t)addr;
        uintptr_t uexe  = (uintptr_t)exe;
        const ZumaAbiHeader *abi = zuma_get_abi();
        uintptr_t rva_lo = 0x41B70u, rva_hi = 0x47750u;
        if (abi && abi->edition == ZUMA_ED_VC80_STEAM)       { rva_lo = 0x0C000u; rva_hi = 0x1A000u; }
        else if (abi && abi->edition == ZUMA_ED_VC80_POPCAP) { rva_lo = 0x4FC00u; rva_hi = 0x64500u; }
        if (uaddr >= uexe + rva_lo && uaddr <= uexe + rva_hi) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
    }
    static LONG n = 0;
    if (InterlockedIncrement(&n) > 6) return EXCEPTION_CONTINUE_SEARCH;
    logf_("CRASH code=%08lX addr=%p (%s+0x%lX)", (unsigned long)code, addr,
          mbi.AllocationBase == (void *)self ? "zumacplxcredit.dll" : "Zuma.exe",
          (unsigned long)((uint8_t *)addr - (uint8_t *)mbi.AllocationBase));
    logf_("CRASH regs eip=%08lX esp=%08lX ebp=%08lX eax=%08lX ecx=%08lX edx=%08lX esi=%08lX edi=%08lX",
          ep->ContextRecord->Eip, ep->ContextRecord->Esp, ep->ContextRecord->Ebp, ep->ContextRecord->Eax,
          ep->ContextRecord->Ecx, ep->ContextRecord->Edx, ep->ContextRecord->Esi, ep->ContextRecord->Edi);
    return EXCEPTION_CONTINUE_SEARCH;
}

/* Engine Configuration structure matching .zdata @ offset 0x400 */
#define ZEP_MAGIC 0x4350455A /* "ZEPC" */
#pragma pack(push, 1)
typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t struct_size;
    uint32_t rva_curve_ctor;
    uint32_t rva_curvedesc_ctor;
    uint32_t rva_str_assign;
    uint32_t rva_curve_init;
    uint32_t rva_op_new;
    uint32_t rva_add_hole;
    uint32_t rva_set_percent;
    uint32_t rva_set_something;
    uint32_t sizeof_curve;
    uint32_t max_holes;
    uint32_t rva_draw_image_rect;    /* Graphics::DrawImage(rect) */
    uint32_t rva_img_dialog_button;  /* Pointer to IMAGE_DIALOG_BUTTON */
    uint32_t rva_font_title;         /* Pointer to FONT_TITLE */
    uint32_t rva_font_header;        /* Pointer to FONT_HEADER */
    uint32_t rva_font_name;          /* Pointer to FONT_NAME */
    uint32_t rva_credits_count;      /* Pointer to credits line count */
    uint32_t rva_credits_table_orig; /* Original credits table */
    uint32_t rva_zuma_app;           /* ZumaApp instance pointer */
    uint32_t rva_font_dialog;        /* Pointer to FONT_DIALOG */
    uint32_t rva_graphics_set_color; /* Graphics::SetColor */
} ZccEngineConfig;
#pragma pack(pop)

typedef void (__thiscall *DrawImageRectFn)(void *g, void *img, int x, int y, const void *srcRect);
typedef void (__thiscall *DrawImageFn)(void *g, void *img, const void *destRect, const void *srcRect);

static DrawImageRectFn g_fn_draw_image_rect  = NULL;
static DrawImageFn     g_fn_draw_image       = NULL;

static void           **g_p_img_dialog_button = NULL;
static void           **g_p_font_title        = NULL;
static void           **g_p_font_header       = NULL;
static void           **g_p_font_name         = NULL;
static void           **g_p_font_dialog       = NULL;
static uint32_t        *g_p_credits_count     = NULL;
static void            *g_p_credits_table_orig= NULL;
static void           **g_p_zuma_app          = NULL;

static int              g_config_valid        = 0;
static int              g_init_attempted      = 0;

static int init_config_(void)
{
    if (g_init_attempted) return g_config_valid;
    g_init_attempted = 1;

    HMODULE base = GetModuleHandleA(NULL);
    if (!base) {
        logf_("Config error: GetModuleHandleA(NULL) failed");
        return 0;
    }
    PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)((char *)base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;

    PIMAGE_SECTION_HEADER sec = IMAGE_FIRST_SECTION(nt);
    const ZccEngineConfig *cfg = NULL;
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (memcmp(sec[i].Name, ".zdata", 6) == 0) {
            char *sec_data = (char *)base + sec[i].VirtualAddress;
            DWORD sec_size = sec[i].Misc.VirtualSize;
            for (DWORD off = 0; off + sizeof(ZccEngineConfig) <= sec_size; off += 4) {
                const ZccEngineConfig *cand = (const ZccEngineConfig *)(sec_data + off);
                if (cand->magic == ZEP_MAGIC) {
                    cfg = cand;
                    break;
                }
            }
            break;
        }
    }

    if (!cfg) {
        logf_("Config error: engine config magic not found in .zdata");
        return 0;
    }

    uintptr_t b = (uintptr_t)base;
    if (cfg->rva_draw_image_rect) {
        g_fn_draw_image_rect = (DrawImageRectFn)(b + cfg->rva_draw_image_rect);
    }
    const ZHU_GraphicsFns *gf = zhu_get_graphics_fns(logf_);
    if (gf && gf->draw_dst_src) {
        g_fn_draw_image = (DrawImageFn)gf->draw_dst_src;
        logf_("Resolved Graphics::DrawImage (dest, src) via AOB at %p", g_fn_draw_image);
    } else if (g_fn_draw_image_rect) {
        uint8_t *p = (uint8_t *)g_fn_draw_image_rect + 0xE0;
        if ((p[0] == 0x55 && p[1] == 0x8B && p[2] == 0xEC) || p[0] == 0xE9) {
            g_fn_draw_image = (DrawImageFn)p;
            logf_("Resolved Graphics::DrawImage (dest, src) at %p", g_fn_draw_image);
        }
    }
    if (cfg->rva_img_dialog_button)
        g_p_img_dialog_button = (void **)(b + cfg->rva_img_dialog_button);
    if (cfg->rva_font_title)
        g_p_font_title = (void **)(b + cfg->rva_font_title);
    if (cfg->rva_font_header)
        g_p_font_header = (void **)(b + cfg->rva_font_header);
    if (cfg->rva_font_name)
        g_p_font_name = (void **)(b + cfg->rva_font_name);
    if (cfg->rva_font_dialog)
        g_p_font_dialog = (void **)(b + cfg->rva_font_dialog);
    if (cfg->rva_credits_count)
        g_p_credits_count = (uint32_t *)(b + cfg->rva_credits_count);
    if (cfg->rva_credits_table_orig)
        g_p_credits_table_orig = (void *)(b + cfg->rva_credits_table_orig);
    if (cfg->rva_zuma_app)
        g_p_zuma_app = (void **)(b + cfg->rva_zuma_app);

    /* Patch CreditsScreen::Draw early line cutoff check so multi-line / tall custom elements (e.g. GitHub button)
       can smoothly scroll completely out of view without disappearing halfway */
    {
        uint8_t *cut_hit = (uint8_t *)zhu_find_unique_pattern(
            "0F 8D ?? ?? 00 00 3B C3 0F 8E ?? ?? 00 00",
            "CreditsScreen::Draw cutoff", logf_);
        if (cut_hit) {
            DWORD old_prot;
            if (VirtualProtect(cut_hit + 6, 8, PAGE_EXECUTE_READWRITE, &old_prot)) {
                memset(cut_hit + 6, 0x90, 8); /* 8x NOP */
                VirtualProtect(cut_hit + 6, 8, old_prot, &old_prot);
                logf_("Patched CreditsScreen::Draw early cutoff check at %p", cut_hit + 6);
            }
        }
    }

    logf_("Config loaded: title_font=%p, btn_img=%p, credits_count_ptr=%p",
          g_p_font_title, g_p_img_dialog_button, g_p_credits_count);
    g_config_valid = 1;
    return 1;
}

/* Credits Table Layout */
typedef struct {
    void *font;        /* +0x00 */
    const char *text;  /* +0x04 */
    int spacing;       /* +0x08 */
} ZccCreditEntry;

#define ZCC_CREDITS_TOTAL 66
#define ZCC_LUXOR_TITLE_IDX 38
#define ZCC_ZULUXER_TITLE_IDX 56
#define ZCC_LOGO_IDX 57
static ZccCreditEntry g_extended_credits[ZCC_CREDITS_TOTAL];
static int g_credits_inited = 0;

/* Glyph tables for 66.67% scaled Luxor NativeAlien48 font (nativealien48.png: 6139x89) */
typedef struct {
    int sx, sy, sw, sh;
    int ox, oy;
    int adv;
} ZccGlyph;

static const ZccGlyph s_luxor_credits_glyphs[] = {
    /* 'L' */ {886, 0, 78, 89, -18, 0, 42},
    /* 'u' */ {3800, 0, 80, 89, -17, 0, 46},
    /* 'x' */ {4062, 0, 82, 89, -19, 0, 44},
    /* 'o' */ {3293, 0, 87, 89, -17, 0, 53},
    /* 'r' */ {3554, 0, 88, 89, -20, 0, 51},
    /* ' ' */ {0, 0, 0, 0, 0, 0, 22},
    /* 'C' */ {170, 0, 79, 89, -17, 0, 44},
    /* 'r' */ {3554, 0, 88, 89, -20, 0, 51},
    /* 'e' */ {2494, 0, 81, 89, -17, 0, 45},
    /* 'd' */ {2403, 0, 90, 89, -18, 0, 55},
    /* 'i' */ {2828, 0, 57, 89, -15, 0, 25},
    /* 't' */ {3717, 0, 82, 89, -19, 0, 40}, /* kerning ts = -4 */
    /* 's' */ {3643, 0, 73, 89, -18, 0, 38}
};
#define ZCC_LUXOR_GLYPHS_COUNT 13
#define ZCC_LUXOR_SCALED_W 371

static const ZccGlyph s_zuluxer_project_glyphs[] = {
    /* 'Z' */ {2072, 0, 80, 89, -19, 0, 42},
    /* 'u' */ {3800, 0, 80, 89, -17, 0, 46},
    /* 'L' */ {886, 0, 78, 89, -18, 0, 42},
    /* 'u' */ {3800, 0, 80, 89, -17, 0, 46},
    /* 'x' */ {4062, 0, 82, 89, -19, 0, 44},
    /* 'e' */ {2494, 0, 81, 89, -17, 0, 45},
    /* 'r' */ {3554, 0, 88, 89, -20, 0, 51},
    /* ' ' */ {0, 0, 0, 0, 0, 0, 22},
    /* 'P' */ {1228, 0, 82, 89, -17, 0, 47},
    /* 'r' */ {3554, 0, 88, 89, -20, 0, 48}, /* kerning ro = -3 */
    /* 'o' */ {3293, 0, 87, 89, -17, 0, 53},
    /* 'j' */ {2886, 0, 64, 89, -17, 0, 30},
    /* 'e' */ {2494, 0, 81, 89, -17, 0, 45},
    /* 'c' */ {2323, 0, 79, 89, -17, 0, 44},
    /* 't' */ {3717, 0, 82, 89, -19, 0, 44}
};
#define ZCC_ZULUXER_GLYPHS_COUNT 15
#define ZCC_ZULUXER_SCALED_W 432

static int is_luxor_alien_atlas_(const void *img)
{
    int w = zhu_img_width(img);
    int h = zhu_img_height(img);
    return (w >= 6000 && w <= 6300 && h >= 85 && h <= 95);
}

static void *probe_alien_img_(uintptr_t ptr)
{
    size_t min_sz = zhu_img_min_bytes();
    if (ptr < 0x10000u || (ptr & 3u) != 0) return NULL;
    if (!IsBadReadPtr((void *)ptr, min_sz)) {
        if (is_luxor_alien_atlas_((const void *)ptr)) {
            return (void *)ptr;
        }
        uintptr_t inner = *(const uintptr_t *)ptr;
        if (inner >= 0x10000u && (inner & 3u) == 0 && !IsBadReadPtr((void *)inner, min_sz)) {
            if (is_luxor_alien_atlas_((const void *)inner)) {
                return (void *)inner;
            }
        }
    }
    return NULL;
}

static void *get_native_alien_image_(void)
{
    static void *s_img = NULL;
    if (s_img) return s_img;
    if (!g_p_font_title || !*g_p_font_title) return NULL;

    uint8_t *font = (uint8_t *)(*g_p_font_title);
    /* ImageFont::mActiveLayerList starts at +0x30 on both VC70 and VC80; _Myhead is at +0x34 (+0x38 is _Mysize on VC80). */
    static const size_t k_list_head_offs[] = { 0x34u, 0x38u };
    for (size_t li = 0; li < sizeof(k_list_head_offs) / sizeof(k_list_head_offs[0]); li++) {
        void *head = *(void **)(font + k_list_head_offs[li]);
        if (head && (uintptr_t)head >= 0x10000 && !IsBadReadPtr(head, 4)) {
            void *node = *(void **)head;
            if (node && (uintptr_t)node >= 0x10000 && node != head && !IsBadReadPtr(node, 0x40)) {
                uint32_t *dwords = (uint32_t *)node;
                for (int i = 2; i < 32; i++) {
                    void *hit = probe_alien_img_((uintptr_t)dwords[i]);
                    if (hit) {
                        s_img = hit;
                        logf_("Located NativeAlien48 Image* at list+0x%X node+0x%X = %p (%dx%d)",
                              (unsigned)k_list_head_offs[li], i * 4, s_img,
                              zhu_img_width(s_img), zhu_img_height(s_img));
                        return s_img;
                    }
                }
            }
        }
    }

    /* Fallback: scan font structure */
    uint32_t *font_dwords = (uint32_t *)font;
    for (int i = 0; i < 64; i++) {
        void *hit = probe_alien_img_((uintptr_t)font_dwords[i]);
        if (hit) {
            s_img = hit;
            logf_("Located NativeAlien48 Image* at font offset 0x%X = %p (2911x90)", i * 4, s_img);
            return s_img;
        }
    }

    logf_("Warning: Could not locate NativeAlien48 Image* (2911x90)");
    return NULL;
}

static int get_credits_center_x_(void)
{
    int screenW = (g_p_zuma_app && *g_p_zuma_app) ? zhu_app_screen_w(*g_p_zuma_app) : 0;
    if (screenW <= 0) screenW = 640;
    return screenW / 2;
}

static int draw_scaled_title_(void *g, const ZccGlyph *glyphs, int count, int scaledW, int lineY)
{
    if (!g || !g_fn_draw_image || !glyphs || count <= 0) return 0;

    void *img = get_native_alien_image_();
    if (!img) return 0;
    int imgW = zhu_img_width(img);
    int imgH = zhu_img_height(img);

    int cx = get_credits_center_x_();
    int curX = cx - scaledW / 2;
    float scale = 2.0f / 3.0f;

    for (int i = 0; i < count; i++) {
        const ZccGlyph *gl = &glyphs[i];
        int adv = (int)(gl->adv * scale + 0.5f);

        if (gl->sw > 0 && gl->sh > 0 && gl->sx + gl->sw <= imgW && gl->sy + gl->sh <= imgH) {
            struct { int x, y, w, h; } srcRect = { gl->sx, gl->sy, gl->sw, gl->sh };
            struct { int x, y, w, h; } destRect = {
                curX + (int)(gl->ox * scale),
                lineY + (int)(gl->oy * scale),
                (int)(gl->sw * scale + 0.5f),
                (int)(gl->sh * scale + 0.5f)
            };
            g_fn_draw_image(g, img, &destRect, &srcRect);
        }

        curX += adv;
    }
    return 1;
}

static void *load_zcc_logo_image_(void)
{
    static void *s_logo_img = NULL;
    static DWORD s_last_probe = 0;
    static int s_probed = 0;

    if (s_logo_img) {
        if (!IsBadReadPtr(s_logo_img, zhu_img_min_bytes())) return s_logo_img;
        s_logo_img = NULL;
    }

    DWORD now = GetTickCount();
    if (s_probed && (now - s_last_probe) < 1000u) return NULL;
    s_probed = 1;
    s_last_probe = now;

    void **p_app = zhu_get_app_ptr(logf_);
    void *fn = zhu_get_sexy_get_image(logf_);
    if (!p_app || IsBadReadPtr(p_app, sizeof(void *)) || !*p_app || !fn) return NULL;

    ZHU_MsvcString ms;
    zhu_init_temp_msvc_string(&ms, "images/zumaluxorlogo");
    void *img = zhu_call_sexy_get_image(fn, *p_app, &ms, 1);
    size_t ta_off = zuma_abi_is_vc80() ? 0x51u : 0x2Du;
    if (img && !IsBadReadPtr(img, ta_off + 2u)) {
        *((uint8_t *)img + ta_off)      = 1; /* mHasTrans */
        *((uint8_t *)img + ta_off + 1u) = 1; /* mHasAlpha */
        s_logo_img = img;
        logf_("Loaded images/zumaluxorlogo -> %p (%dx%d)",
              img, zhu_img_width(img), zhu_img_height(img));
    }
    return s_logo_img;
}

static void draw_zcc_logo_(void *g, int lineY)
{
    void *img = load_zcc_logo_image_();
    if (!g || !img || IsBadReadPtr(img, zhu_img_min_bytes())) {
        g_extended_credits[ZCC_LOGO_IDX].spacing = -33;
        return;
    }

    int imgW = zhu_img_width(img);
    int imgH = zhu_img_height(img);
    if (imgW <= 0 || imgH <= 0 || imgW > 4096 || imgH > 4096) {
        g_extended_credits[ZCC_LOGO_IDX].spacing = -33;
        return;
    }

    int cx = get_credits_center_x_();
    int drawW = imgW;
    int drawH = imgH;

    if (drawW <= 460 && drawH <= 200 && g_fn_draw_image_rect) {
        struct { int x, y, w, h; } srcRect = { 0, 0, imgW, imgH };
        g_fn_draw_image_rect(g, img, cx - drawW / 2, lineY, &srcRect);
    } else if (g_fn_draw_image) {
        if (drawW > 420) {
            drawH = (drawH * 420) / drawW;
            drawW = 420;
        }
        if (drawH > 190) {
            drawW = (drawW * 190) / drawH;
            drawH = 190;
        }
        struct { int x, y, w, h; } srcRect  = { 0, 0, imgW, imgH };
        struct { int x, y, w, h; } destRect = { cx - drawW / 2, lineY, drawW, drawH };
        g_fn_draw_image(g, img, &destRect, &srcRect);
    } else {
        g_extended_credits[ZCC_LOGO_IDX].spacing = -33;
        return;
    }

    /* Entry ZCC_LOGO_IDX uses f_header (height 33); adjust spacing so Project Lead begins 20px below logo bottom. */
    g_extended_credits[ZCC_LOGO_IDX].spacing = drawH - 33 + 20;
}

/* ---------------------------------------------------------------- EXPORTS */

EXPORT void * __cdecl ZCC_GetCreditsTable(void)
{
    if (!init_config_()) return NULL;

    if (!g_credits_inited) {
        if (g_p_credits_table_orig) {
            memcpy(g_extended_credits, g_p_credits_table_orig, 38 * sizeof(ZccCreditEntry));
            /* Add spacing after original PopCap credits end (Tristan Monnastes) */
            g_extended_credits[37].spacing = 48;
        }

        void *f_title  = (g_p_font_title  && *g_p_font_title)  ? *g_p_font_title  : NULL;
        void *f_header = (g_p_font_header && *g_p_font_header) ? *g_p_font_header : NULL;
        void *f_name   = (g_p_font_name   && *g_p_font_name)   ? *g_p_font_name   : NULL;

        /* 38..55: Luxor Credits (MumboJumbo, LLC) */
        g_extended_credits[ZCC_LUXOR_TITLE_IDX] = (ZccCreditEntry){ f_title,  "Luxor Credits",    -14 };
        g_extended_credits[39] = (ZccCreditEntry){ f_header, "Design",               2 };
        g_extended_credits[40] = (ZccCreditEntry){ f_name,   "Scott Hansen",        26 };
        g_extended_credits[41] = (ZccCreditEntry){ f_header, "Art",                  2 };
        g_extended_credits[42] = (ZccCreditEntry){ f_name,   "Chad Woyewodzic",     26 };
        g_extended_credits[43] = (ZccCreditEntry){ f_header, "Programming",          2 };
        g_extended_credits[44] = (ZccCreditEntry){ f_name,   "Darren Walker",        0 };
        g_extended_credits[45] = (ZccCreditEntry){ f_name,   "Tom Wong",             0 };
        g_extended_credits[46] = (ZccCreditEntry){ f_name,   "Jay Halderman",       26 };
        g_extended_credits[47] = (ZccCreditEntry){ f_header, "Sound Design",         2 };
        g_extended_credits[48] = (ZccCreditEntry){ f_name,   "dSonic",              26 };
        g_extended_credits[49] = (ZccCreditEntry){ f_header, "Biz",                  2 };
        g_extended_credits[50] = (ZccCreditEntry){ f_name,   "Ron Dimant",           0 };
        g_extended_credits[51] = (ZccCreditEntry){ f_name,   "Mark Cottam",         26 };
        g_extended_credits[52] = (ZccCreditEntry){ f_header, "Testers",              2 };
        g_extended_credits[53] = (ZccCreditEntry){ f_name,   "Rick Posey",           0 };
        g_extended_credits[54] = (ZccCreditEntry){ f_name,   "Heath Foreman",        0 };
        g_extended_credits[55] = (ZccCreditEntry){ f_name,   "Michael Sanford",     48 };

        /* 56..57: ZuLuxer Project Title & Transparent Logo Banner */
        g_extended_credits[ZCC_ZULUXER_TITLE_IDX] = (ZccCreditEntry){ f_title,  "ZuLuxer Project", -18 };
        g_extended_credits[ZCC_LOGO_IDX]          = (ZccCreditEntry){ f_header, ZCC_LOGO_SENTINEL, -33 };

        /* 58..62: Lead / Engineering / Reverse Engineering / Concept */
        g_extended_credits[58] = (ZccCreditEntry){ f_header, "Project Lead",        -4 };
        g_extended_credits[59] = (ZccCreditEntry){ f_header, "Software Developer",  -4 };
        g_extended_credits[60] = (ZccCreditEntry){ f_header, "Reverse Engineer",    -4 };
        g_extended_credits[61] = (ZccCreditEntry){ f_header, "Concept Designer",     2 };
        g_extended_credits[62] = (ZccCreditEntry){ f_name,   "Rizky Bayuu",         28 };

        /* 63..65: Level Designers */
        g_extended_credits[63] = (ZccCreditEntry){ f_header, "Level Designer",       2 };
        g_extended_credits[64] = (ZccCreditEntry){ f_name,   "Rizky Bayuu",          0 };
        g_extended_credits[65] = (ZccCreditEntry){ f_name,   "Alex Zuma",           60 };

        g_credits_inited = 1;
        logf_("Extended credits table initialized (total entries: %d)", ZCC_CREDITS_TOTAL);
    }

    if (g_p_credits_count) {
        *g_p_credits_count = ZCC_CREDITS_TOTAL;
    }

    return (void *)(&g_extended_credits[0].text);
}

EXPORT void __cdecl ZCC_PreDrawCreditLine(void *creditsScreen, void *g, void *font, const char *text, int lineY)
{
    (void)creditsScreen;
    (void)font;
    if (!text) return;

    if (strcmp(text, "Luxor Credits") == 0) {
        if (draw_scaled_title_(g, s_luxor_credits_glyphs, ZCC_LUXOR_GLYPHS_COUNT, ZCC_LUXOR_SCALED_W, lineY)) {
            g_extended_credits[ZCC_LUXOR_TITLE_IDX].text = "";
        }
    } else if (g_extended_credits[ZCC_LUXOR_TITLE_IDX].text[0] == '\0') {
        g_extended_credits[ZCC_LUXOR_TITLE_IDX].text = "Luxor Credits";
    }

    if (strcmp(text, "ZuLuxer Project") == 0) {
        if (draw_scaled_title_(g, s_zuluxer_project_glyphs, ZCC_ZULUXER_GLYPHS_COUNT, ZCC_ZULUXER_SCALED_W, lineY)) {
            g_extended_credits[ZCC_ZULUXER_TITLE_IDX].text = "";
        }
    } else if (g_extended_credits[ZCC_ZULUXER_TITLE_IDX].text[0] == '\0') {
        g_extended_credits[ZCC_ZULUXER_TITLE_IDX].text = "ZuLuxer Project";
    }

    if (strcmp(text, ZCC_LOGO_SENTINEL) == 0) {
        draw_zcc_logo_(g, lineY);
        g_extended_credits[ZCC_LOGO_IDX].text = "";
    } else if (g_extended_credits[ZCC_LOGO_IDX].text[0] == '\0') {
        g_extended_credits[ZCC_LOGO_IDX].text = ZCC_LOGO_SENTINEL;
    }
}

EXPORT int __cdecl ZCC_OnMouseDown(void *widget, int x, int y)
{
    (void)widget;
    (void)x;
    (void)y;
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID res)
{
    (void)res;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        AddVectoredExceptionHandler(0, veh_);
        init_config_();
        logf_("zumacplxcredit.dll loaded");
    }
    return TRUE;
}
