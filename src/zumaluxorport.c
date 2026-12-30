/*
 * zumaluxorport.c - Authentic Luxor Pyramid Z-Order & Danger Indicator Engine
 *
 * Exclusive sidecar DLL for ZuLuxer (Zuma Deluxe -> Zuma Luxor Enhanced).
 *
 * Responsibilities:
 *   1. Reverses Ball vs Pitcover (Pyramid) draw hierarchy during active
 *      gameplay (Board::DrawPlaying) and Skull Defeat (TransitionMgr State 6,
 *      per Rule 13.4):
 *        - IMAGE_HOLE (shadow base) renders BEFORE balls (underneath).
 *        - IMAGE_HOLE_COVER (Luxor pyramid, 12-frame Green -> Red) is deferred
 *          and renders AFTER BallDrawer::Draw (ON TOP of balls), so balls roll
 *          naturally INTO and UNDER the pyramid tunnel arch.
 *   2. Keeps IMAGE_HOLE & IMAGE_HOLE_COVER strictly upright (angle = 0.0) in
 *      both 2D software and 3D hardware accelerated modes.
 *   3. Preserves immediate upright drawing during non-playing states (Level
 *      Intro, Win, Transitions, Thumbnails, Credits, Help Screen) so the
 *      pyramid never vanishes.
 *   4. Uses 100% dynamic AOB scanning & instruction decoding via
 *      zuma_hook_util.h (zero hardcoded VAs; works across VC70 & VC80).
 *   5. Coexists seamlessly with zumapriority.dll (invoked from DrawExtDrawer)
 *      and falls back to post-BallDrawer::Draw hooks when zumapriority.dll
 *      is disabled.
 */

#define ZUMALUXORPORT_EXPORTS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#include "zumaluxorport.h"
#include "zuma_hook_util.h"

/* Directional pyramid bitmask (15 non-empty variants: B=1, L=2, R=4, T=8) */
#define ZLP_DIR_BOTTOM 0x1u
#define ZLP_DIR_LEFT   0x2u
#define ZLP_DIR_RIGHT  0x4u
#define ZLP_DIR_TOP    0x8u
#define ZLP_PI         3.14159265358979323846f
#define ZLP_TWO_PI     6.28318530717958647692f

static const char *const k_zlp_dir_tags[16] = {
    NULL, "b", "l", "bl", "r", "br", "lr", "blr",
    "t", "tb", "tl", "tbl", "tr", "tbr", "tlr", "tblr"
};

/* ---------------- Logging ---------------- */
static CRITICAL_SECTION g_zlp_log_cs;
static int g_zlp_log_init = 0;

static void zlp_log(const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    char *sl = strrchr(path, '\\');
    if (sl) sl[1] = '\0';
    strncat(path, "zumatest.log", MAX_PATH - strlen(path) - 1);

    if (g_zlp_log_init) EnterCriticalSection(&g_zlp_log_cs);
    FILE *f = fopen(path, "a");
    if (f) {
        fprintf(f, "[ZLP] %s\n", buf);
        fclose(f);
    }
    if (g_zlp_log_init) LeaveCriticalSection(&g_zlp_log_cs);
}

/* ---------------- Checker runtime enable query ---------------- */
typedef int (__cdecl *ZDC_IsEnabledFn)(const char *dll_name);

static int zlp_is_enabled_by_checker(void) {
    HMODULE hChk = GetModuleHandleA("zumadllchecker.dll");
    if (!hChk) return 1;
    ZDC_IsEnabledFn fn = (ZDC_IsEnabledFn)(void *)GetProcAddress(hChk, "ZDC_IsModuleEnabled");
    if (!fn) return 1;
    return fn("zumaluxorport.dll") ? 1 : 0;
}

/* ---------------- Resolved SexyApp / Zuma symbols ---------------- */
typedef struct {
    int height;
    int width;
} ZLP_DummyHdr;

typedef struct {
    int x, y, w, h;
} ZLP_Rect;

typedef void (__thiscall *ZLP_HoleMgrDrawFn)(void *hm, void *g);
typedef void (__thiscall *ZLP_HoleMgrDrawHoleFn)(void *hm, void *g, int idx);
typedef void (__thiscall *ZLP_HoleMgrDrawAnimBgFn)(void *hm, void *g);
typedef void (__thiscall *ZLP_HoleMgrPlaceHoleFn)(void *hm, int curve_idx, int cx, int cy, float angle);
typedef void (__thiscall *ZLP_DrawImageFn)(void *g, void *img, int x, int y);
typedef void (__thiscall *ZLP_DrawImageCelFn)(void *g, void *img, int x, int y, int cel);
typedef void (__thiscall *ZLP_DrawImageRotFn)(void *g, void *img, int x, int y, double ang, const ZLP_Rect *src);
typedef unsigned char (__thiscall *ZLP_Is3DFn)(void *app);
typedef void (__thiscall *ZLP_SetBoolFn)(void *g, int v);
typedef void *(__thiscall *ZLP_ColorCtorFn)(void *color_out, int r, int g, int b);
typedef void (__thiscall *ZLP_SetColorFn)(void *g, const void *color);
typedef void (__thiscall *ZLP_BallDrawerDrawFn)(void *drawer, void *g, void *hm, void *cm);
typedef int  (__thiscall *ZLP_DoPathSparklesFn)(void *cm, int startWP, int startDelay, uint8_t playSound);
typedef int  (__thiscall *ZLP_WpNumPointsFn)(void *cm);
typedef void (__thiscall *ZLP_WpGetPointFn)(void *cm, int wp, int *x, int *y, int *pri);
typedef void (__thiscall *ZLP_AddSparkleFn)(void *sm, float x, float y, float vx, float vy, int pri, int dur, int delay, uint32_t color);
typedef void (__thiscall *ZLP_AddSoundFn)(void *sndm, int snd_id, int delay, int zero_arg, float pan);
typedef void (__thiscall *ZLP_OpenHoleFn)(void *hm, int curve_idx, int delay);

/* HoleMgr offsets (verified identical in VC70 1.0.0.1 & VC80 1.1.0.0) */
#define ZLP_HM_BG_IMG_OFF      0x4Cu
#define ZLP_HM_IS_ANIM_BG_OFF  0x59u
#define ZLP_HM_COUNT_OFF       0x74u
#define ZLP_HM_MAP_OFF         0x78u
#define ZLP_HM_HOLE_BASE_OFF   0x90u
#define ZLP_HM_HOLE_STRIDE     0x38u
#define ZLP_HOLE_X_OFF         0x00u /* +0x90 */
#define ZLP_HOLE_Y_OFF         0x04u /* +0x94 */
#define ZLP_HOLE_CEL_OFF       0x08u /* +0x98 */
#define ZLP_HOLE_FLASH_OFF     0x0Cu /* +0x9C */
#define ZLP_HOLE_ANGLE_OFF     0x10u /* +0xA0 */
#define ZLP_HOLE_PCT_BASE_OFF  0x14u /* +0xA4 (float[3], verified from FUN_00402790) */

/* Sexy::Image offsets */
#define ZLP_IMG_W_OFF          0x04u
#define ZLP_IMG_H_OFF          0x08u
#define ZLP_IMG_NUMROWS_OFF    0x0Cu

static struct {
    void **pp_hole_img;         /* IMAGE_HOLE (DAT_00547e88) */
    void **pp_hole_cover_img;   /* IMAGE_HOLE_COVER (DAT_00548038) */
    void **pp_app;              /* gSexyAppBase (DAT_0057ef00) */
    ZLP_Is3DFn fn_is_3d;
    ZLP_DrawImageFn fn_draw_img;
    ZLP_DrawImageCelFn fn_draw_cel;
    ZLP_DrawImageRotFn fn_draw_rot;
    ZLP_SetBoolFn fn_set_colorize;
    ZLP_SetBoolFn fn_set_drawmode;
    ZLP_ColorCtorFn fn_color_ctor;
    ZLP_SetColorFn fn_set_color;
    ZLP_HoleMgrDrawAnimBgFn fn_draw_anim_bg;
    ZLP_HoleMgrDrawFn fn_holemgr_draw;
    ZLP_HoleMgrDrawHoleFn fn_holemgr_drawhole;
    ZLP_HoleMgrPlaceHoleFn fn_holemgr_placehole;
    ZLP_BallDrawerDrawFn fn_balldrawer_draw;
    ZLP_DoPathSparklesFn fn_do_path_sparkles;
    ZLP_WpNumPointsFn fn_wp_num_points;
    ZLP_WpGetPointFn fn_wp_get_point;
    ZLP_AddSparkleFn fn_add_sparkle;
    ZLP_AddSoundFn fn_add_sound;
    ZLP_OpenHoleFn fn_open_hole;
    int *p_snd_trail_light;
    int *p_snd_trail_light_end;
} g_zlp;

static volatile LONG g_zlp_active = 0;
static volatile int g_zlp_defer_cover = 0;
static volatile int g_zlp_has_deferred = 0;
static void *volatile g_zlp_deferred_hm = NULL;

/* Per-HoleMgr thread-safe 8-slot LRU table (prevents CreateCachedThumbnail's stack
 * HoleMgr from clobbering Board->mHoleMgr) + lazy-loaded 15-variant sprite cache */
#define ZLP_HM_SLOTS 8
typedef struct {
    void *hm;
    uint8_t masks[16];
    float res_sum[16];
    int res_cnt[16];
    uint32_t seq;
} ZlpHmSlot;

static CRITICAL_SECTION g_zlp_hm_cs;
static volatile LONG g_zlp_hm_cs_init = 0; /* 0=uninit, 1=initing, 2=ready */
static ZlpHmSlot g_zlp_hm_slots[ZLP_HM_SLOTS];
static uint32_t g_zlp_hm_seq = 1;
static void *g_zlp_dir_imgs[16];
static uint8_t g_zlp_dir_tried[16];
static void *g_zlp_hole_rot_img = NULL;
static uint8_t g_zlp_hole_rot_tried = 0;

static void zlp_ensure_hm_cs(void) {
    if (InterlockedCompareExchange(&g_zlp_hm_cs_init, 1, 0) == 0) {
        InitializeCriticalSection(&g_zlp_hm_cs);
        InterlockedExchange(&g_zlp_hm_cs_init, 2);
    } else {
        while (g_zlp_hm_cs_init != 2) Sleep(0);
    }
}

static ZlpHmSlot *zlp_find_hm_slot_locked(void *hm) {
    if (!hm) return NULL;
    for (int i = 0; i < ZLP_HM_SLOTS; i++) {
        if (g_zlp_hm_slots[i].hm == hm) return &g_zlp_hm_slots[i];
    }
    return NULL;
}

static ZlpHmSlot *zlp_get_or_alloc_hm_slot_locked(void *hm, int reset_if_zero) {
    ZlpHmSlot *s = zlp_find_hm_slot_locked(hm);
    if (!s) {
        int pick = 0;
        uint32_t oldest = 0xFFFFFFFFu;
        for (int i = 0; i < ZLP_HM_SLOTS; i++) {
            if (!g_zlp_hm_slots[i].hm) { pick = i; break; }
            if (g_zlp_hm_slots[i].seq < oldest) {
                oldest = g_zlp_hm_slots[i].seq;
                pick = i;
            }
        }
        s = &g_zlp_hm_slots[pick];
        memset(s, 0, sizeof(*s));
        s->hm = hm;
    } else if (reset_if_zero) {
        memset(s->masks, 0, sizeof(s->masks));
        memset(s->res_sum, 0, sizeof(s->res_sum));
        memset(s->res_cnt, 0, sizeof(s->res_cnt));
    }
    s->seq = g_zlp_hm_seq++;
    return s;
}

/* Saved original call targets for teardown */
#define ZLP_MAX_CALL_PATCHES 4
typedef struct {
    uint8_t *site;
    int32_t orig_rel;
} ZLP_CallPatch;

static ZLP_CallPatch g_hm_draw_patches[ZLP_MAX_CALL_PATCHES];
static int g_hm_draw_patch_cnt = 0;
static ZLP_CallPatch g_bd_draw_patches[ZLP_MAX_CALL_PATCHES];
static int g_bd_draw_patch_cnt = 0;

static ZHU_Hook g_hk_holemgr_draw;
static int g_hk_holemgr_draw_ok = 0;
static ZHU_Hook g_hk_drawhole;
static int g_hk_drawhole_ok = 0;
static ZHU_Hook g_hk_placehole;
static int g_hk_placehole_ok = 0;
static ZHU_Hook g_hk_pathsparkles;
static int g_hk_pathsparkles_ok = 0;

/* Authentic Luxor wild_pal.jpg 16-color iridescent rainbow palette (sampled from data.mjz) */
static const uint32_t k_zlp_wild_pal[16] = {
    0xFF0300u, 0xFE6A00u, 0xFFE401u, 0xCCFE00u,
    0x56FF01u, 0x00FF05u, 0x00FE5Du, 0x01FFCBu,
    0x00E6FFu, 0x0073FEu, 0x0007FFu, 0x4900FFu,
    0xBB00FFu, 0xFF00F4u, 0xFF007Au, 0xFE000Au
};

/* Golden Bonus Scarab path animation state (Level Win path sweep, up to 2 simultaneous curves) */
#define ZLP_MAX_SCARAB_TRAILS 2
#define ZLP_MAX_SCARAB_PTS    512
typedef struct {
    int   active;
    DWORD start_tick_ms;
    int   start_delay;
    int   count;
    float px[ZLP_MAX_SCARAB_PTS];
    float py[ZLP_MAX_SCARAB_PTS];
    float ang[ZLP_MAX_SCARAB_PTS];
} ZLP_ScarabTrail;

static ZLP_ScarabTrail g_zlp_scarabs[ZLP_MAX_SCARAB_TRAILS];
static void *g_zlp_scarab_img = NULL;
static uint8_t g_zlp_scarab_tried = 0;
static uint32_t g_zlp_rng_state = 0x5A17C39Du;

static uint32_t zlp_rand_u32(void) {
    uint32_t x = g_zlp_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_zlp_rng_state = x ? x : 1u;
    return g_zlp_rng_state;
}

static float zlp_rand_sym(float amp) {
    return (((float)(zlp_rand_u32() & 0xFFFFu) / 32767.5f) - 1.0f) * amp;
}

static void *zlp_get_bonus_scarab_img(void) {
    if (g_zlp_scarab_img) return g_zlp_scarab_img;
    if (g_zlp_scarab_tried) return NULL;
    g_zlp_scarab_tried = 1;
    if (!g_zlp.pp_app || !*g_zlp.pp_app) return NULL;
    void *fn_gi = zhu_get_sexy_get_image(zlp_log);
    if (!fn_gi) return NULL;
    ZHU_MsvcString ms;
    zhu_init_temp_msvc_string(&ms, "images/bonus_scarab");
    void *img = zhu_call_sexy_get_image(fn_gi, *g_zlp.pp_app, &ms, 1);
    if (img) {
        g_zlp_scarab_img = img;
        zlp_log("Loaded Luxor Golden Bonus Scarab 'images/bonus_scarab' -> %p", img);
    } else {
        zlp_log("WARN: images/bonus_scarab not found -- skipping scarab sprite");
    }
    return g_zlp_scarab_img;
}

static void zlp_draw_bonus_scarabs(void *graphics) {
    if (!graphics || !g_zlp.fn_draw_rot) return;
    DWORD now = GetTickCount();
    int any_active = 0;
    for (int t = 0; t < ZLP_MAX_SCARAB_TRAILS; t++) {
        if (g_zlp_scarabs[t].active) { any_active = 1; break; }
    }
    if (!any_active) return;

    void *img = zlp_get_bonus_scarab_img();
    if (!img) return;
    int iw = *(const int *)((const uint8_t *)img + ZLP_IMG_W_OFF);
    int ih = *(const int *)((const uint8_t *)img + ZLP_IMG_H_OFF);
    if (iw <= 0 || ih <= 0) return;

    ZLP_Rect src;
    src.x = 0; src.y = 0; src.w = iw; src.h = ih;

    for (int t = 0; t < ZLP_MAX_SCARAB_TRAILS; t++) {
        ZLP_ScarabTrail *tr = &g_zlp_scarabs[t];
        if (!tr->active || tr->count <= 0) continue;
        int tick_10ms = (int)((now - tr->start_tick_ms) / 10u);
        int idx = tick_10ms - tr->start_delay;
        if (idx < 0) continue;
        if (idx >= tr->count) {
            tr->active = 0;
            continue;
        }
        int dx = (int)(tr->px[idx] - (float)iw * 0.5f + 0.5f);
        int dy = (int)(tr->py[idx] - (float)ih * 0.5f + 0.5f);
        g_zlp.fn_draw_rot(graphics, img, dx, dy, (double)tr->ang[idx], &src);
    }
}

/* ---------------- Directional, residual rotation & danger threshold helpers ---------------- */
static uint8_t zlp_decompose_angle(float angle, float *out_residual) {
    while (angle < 0.0f) angle += ZLP_TWO_PI;
    while (angle >= ZLP_TWO_PI) angle -= ZLP_TWO_PI;
    const float q = ZLP_PI * 0.25f;
    uint8_t bit;
    float res;
    if (angle < q) {
        bit = ZLP_DIR_BOTTOM; res = angle;                  /* [0, +45 deg) */
    } else if (angle >= 7.0f * q) {
        bit = ZLP_DIR_BOTTOM; res = angle - ZLP_TWO_PI;     /* [-45 deg, 0) */
    } else if (angle < 3.0f * q) {
        bit = ZLP_DIR_RIGHT;  res = angle - ZLP_PI * 0.5f;  /* 90 deg +/- 45 deg */
    } else if (angle < 5.0f * q) {
        bit = ZLP_DIR_TOP;    res = angle - ZLP_PI;         /* 180 deg +/- 45 deg */
    } else {
        bit = ZLP_DIR_LEFT;   res = angle - ZLP_PI * 1.5f;  /* 270 deg +/- 45 deg */
    }
    if (out_residual) {
        /* Match vanilla Zuma HoleMgr::PlaceHole cardinal snap threshold (_DAT_004fe520 = 0.20 rad = 11.459 deg) */
        if (fabsf(res) < 0.20f) res = 0.0f;
        *out_residual = res;
    }
    return bit;
}

static float zlp_get_hole_residual(void *hm, int idx, const uint8_t *h) {
    const float q = ZLP_PI * 0.25f;
    float res = 0.0f;
    int found = 0;
    if (hm && idx >= 0 && idx < 16) {
        zlp_ensure_hm_cs();
        EnterCriticalSection(&g_zlp_hm_cs);
        ZlpHmSlot *s = zlp_find_hm_slot_locked(hm);
        if (s && s->res_cnt[idx] > 0) {
            res = s->res_sum[idx] / (float)s->res_cnt[idx];
            s->seq = g_zlp_hm_seq++;
            found = 1;
        }
        LeaveCriticalSection(&g_zlp_hm_cs);
    }
    if (!found) {
        float ang = *(const float *)(h + ZLP_HOLE_ANGLE_OFF);
        zlp_decompose_angle(ang, &res);
    }
    if (res < -q) res = -q;
    if (res > q)  res = q;
    return res;
}

static void *zlp_get_hole_rot_img(void) {
    if (g_zlp_hole_rot_img) return g_zlp_hole_rot_img;
    if (g_zlp_hole_rot_tried) return NULL;
    g_zlp_hole_rot_tried = 1;
    if (!g_zlp.pp_app || !*g_zlp.pp_app) return NULL;
    void *fn_gi = zhu_get_sexy_get_image(zlp_log);
    if (!fn_gi) return NULL;

    ZHU_MsvcString ms;
    zhu_init_temp_msvc_string(&ms, "images/hole_rot");
    void *img = zhu_call_sexy_get_image(fn_gi, *g_zlp.pp_app, &ms, 1);
    if (img) {
        *(int *)((uint8_t *)img + ZLP_IMG_NUMROWS_OFF) = 19;
        g_zlp_hole_rot_img = img;
        zlp_log("Loaded fixed-sun rotated shadow strip 'images/hole_rot' -> %p", img);
        return img;
    }
    zlp_log("WARN: failed to load 'images/hole_rot', falling back to IMAGE_HOLE");
    return NULL;
}

static int zlp_compute_danger_cel(const uint8_t *h, int raw_cel) {
    float max_pct = 0.0f;
    for (int c = 0; c < 3; c++) {
        float p = *(const float *)(h + ZLP_HOLE_PCT_BASE_OFF + (size_t)c * 4u);
        if (p > max_pct) max_pct = p;
    }
    if (max_pct <= 0.0001f && raw_cel > 0) {
        max_pct = (float)raw_cel / 11.0f;
    }
    if (max_pct <= 0.01f) return 0; /* Emerald */
    if (max_pct < 0.32f) {
        /* Yellow: cels 1..3 */
        int cel = 1 + (int)(((max_pct - 0.01f) / 0.31f) * 3.0f);
        if (cel > 3) cel = 3;
        return cel;
    }
    if (max_pct < 0.60f) {
        /* Orange: cels 4..6 */
        int cel = 4 + (int)(((max_pct - 0.32f) / 0.28f) * 3.0f);
        if (cel > 6) cel = 6;
        return cel;
    }
    if (max_pct >= 1.0f) return 11;
    /* Critical Red + warning flare: cels 7..11 */
    int cel = 7 + (int)(((max_pct - 0.60f) / 0.40f) * 5.0f);
    if (cel < 7) cel = 7;
    if (cel > 11) cel = 11;
    return cel;
}

static void *zlp_get_cover_for_mask(uint8_t mask) {
    void *fallback = (g_zlp.pp_hole_cover_img) ? *g_zlp.pp_hole_cover_img : NULL;
    mask &= 0x0Fu;
    if (mask <= 1u || !k_zlp_dir_tags[mask]) return fallback;
    if (g_zlp_dir_imgs[mask]) return g_zlp_dir_imgs[mask];
    if (g_zlp_dir_tried[mask]) return fallback;
    g_zlp_dir_tried[mask] = 1;

    if (!g_zlp.pp_app || !*g_zlp.pp_app) return fallback;
    void *fn_gi = zhu_get_sexy_get_image(zlp_log);
    if (!fn_gi) return fallback;

    char path[64];
    snprintf(path, sizeof(path), "images/pitcover_%s", k_zlp_dir_tags[mask]);
    ZHU_MsvcString ms;
    zhu_init_temp_msvc_string(&ms, path);
    void *img = zhu_call_sexy_get_image(fn_gi, *g_zlp.pp_app, &ms, 1);
    if (img) {
        *(int *)((uint8_t *)img + ZLP_IMG_NUMROWS_OFF) = 12;
        g_zlp_dir_imgs[mask] = img;
        zlp_log("Loaded directional pyramid sprite '%s' -> %p", path, img);
        return img;
    }
    zlp_log("WARN: failed to load '%s', falling back to pitcover.gif", path);
    return fallback;
}

static uint8_t zlp_get_hole_mask(void *hm, int idx, const uint8_t *h) {
    if (hm && idx >= 0 && idx < 16) {
        uint8_t mask = 0;
        zlp_ensure_hm_cs();
        EnterCriticalSection(&g_zlp_hm_cs);
        ZlpHmSlot *s = zlp_find_hm_slot_locked(hm);
        if (s && s->masks[idx]) {
            mask = s->masks[idx];
            s->seq = g_zlp_hm_seq++;
        }
        LeaveCriticalSection(&g_zlp_hm_cs);
        if (mask) return mask;
    }
    float ang = *(const float *)(h + ZLP_HOLE_ANGLE_OFF);
    return zlp_decompose_angle(ang, NULL);
}

/* ---------------- Safe call helpers ---------------- */
static int zlp_is_3d(void) {
    if (!g_zlp.pp_app || !*g_zlp.pp_app || !g_zlp.fn_is_3d) return 0;
    return g_zlp.fn_is_3d(*g_zlp.pp_app) ? 1 : 0;
}

static void zlp_draw_hole_shadow(void *g, int x, int y, double residual_rad) {
    if (!g) return;
    void *rot_img = zlp_get_hole_rot_img();
    if (rot_img) {
        int img_w = *(const int *)((const uint8_t *)rot_img + ZLP_IMG_W_OFF);
        int img_h = *(const int *)((const uint8_t *)rot_img + ZLP_IMG_H_OFF);
        int rows  = *(const int *)((const uint8_t *)rot_img + ZLP_IMG_NUMROWS_OFF);
        if (rows <= 0) rows = 19;
        double deg = residual_rad * (180.0 / (double)ZLP_PI);
        int frame = (int)floor((deg + 45.0) / 5.0 + 0.5);
        if (frame < 0) frame = 0;
        if (frame >= rows) frame = rows - 1;
        int sx = x - 24; /* (88 - 136) / 2 */
        int sy = y - 24;
        if (zlp_is_3d() && g_zlp.fn_draw_rot) {
            int cel_h = img_h / rows;
            ZLP_Rect src;
            src.x = 0;
            src.y = frame * cel_h;
            src.w = img_w;
            src.h = cel_h;
            g_zlp.fn_draw_rot(g, rot_img, sx, sy, 0.0, &src);
            return;
        } else if (g_zlp.fn_draw_cel) {
            g_zlp.fn_draw_cel(g, rot_img, sx, sy, frame);
            return;
        }
    }
    /* Safe fallback to canonical 88x88 IMAGE_HOLE */
    if (!g_zlp.pp_hole_img || !*g_zlp.pp_hole_img) return;
    void *img = *g_zlp.pp_hole_img;
    if (zlp_is_3d() && g_zlp.fn_draw_rot) {
        g_zlp.fn_draw_rot(g, img, x, y, 0.0, NULL);
    } else if (g_zlp.fn_draw_img) {
        g_zlp.fn_draw_img(g, img, x, y);
    }
}

static void zlp_draw_hole_cover(void *g, void *img, int x, int y, int cel, double residual_rad) {
    if (!g || !img) return;
    int img_w = *(const int *)((const uint8_t *)img + ZLP_IMG_W_OFF);
    int img_h = *(const int *)((const uint8_t *)img + ZLP_IMG_H_OFF);
    int rows  = *(const int *)((const uint8_t *)img + ZLP_IMG_NUMROWS_OFF);
    if (rows <= 0) rows = 1;
    if (cel < 0) cel = 0;
    if (cel >= rows) cel = rows - 1;

    /* Continuous residual rotation in BOTH 2D & 3D modes when |residual| > 0.3 deg */
    if (fabs(residual_rad) > 0.005 && g_zlp.fn_draw_rot) {
        int cel_h = img_h / rows;
        ZLP_Rect src;
        src.x = 0;
        src.y = cel * cel_h;
        src.w = img_w;
        src.h = cel_h;
        g_zlp.fn_draw_rot(g, img, x, y, residual_rad, &src);
    } else if (zlp_is_3d() && g_zlp.fn_draw_rot) {
        int cel_h = img_h / rows;
        ZLP_Rect src;
        src.x = 0;
        src.y = cel * cel_h;
        src.w = img_w;
        src.h = cel_h;
        g_zlp.fn_draw_rot(g, img, x, y, 0.0, &src);
    } else if (g_zlp.fn_draw_cel) {
        g_zlp.fn_draw_cel(g, img, x, y, cel);
    }
}

/* ---------------- Public API ---------------- */
int ZLP_API ZLP_IsActive(void) {
    return g_zlp_active ? 1 : 0;
}

void ZLP_API ZLP_DrawDeferredHoleCovers(void *graphics, void *holemgr) {
    if (!g_zlp_active || !g_zlp_has_deferred || !graphics) return;
    void *hm = holemgr ? holemgr : g_zlp_deferred_hm;
    g_zlp_has_deferred = 0;
    g_zlp_deferred_hm = NULL;
    if (!hm) return;

    int count = *(const int *)((const uint8_t *)hm + ZLP_HM_COUNT_OFF);
    if (count <= 0 || count > 16) return;

    /* Pass 1: draw fixed-sun rotated PNG cast shadow OVER both map and approaching balls
     * so balls entering the pyramid darken naturally underneath the shadow. */
    for (int i = 0; i < count; i++) {
        const uint8_t *h = (const uint8_t *)hm + ZLP_HM_HOLE_BASE_OFF + (size_t)i * ZLP_HM_HOLE_STRIDE;
        int x     = *(const int *)(h + ZLP_HOLE_X_OFF);
        int y     = *(const int *)(h + ZLP_HOLE_Y_OFF);
        float res = zlp_get_hole_residual(hm, i, h);
        zlp_draw_hole_shadow(graphics, x, y, (double)res);
    }

    /* Pass 1.5: draw Luxor Golden Bonus Scarab (during Level Win path sweep)
     * after shadow so it enters cleanly underneath the pyramid roof! */
    zlp_draw_bonus_scarabs(graphics);

    /* Pass 2: draw directional PNG pyramid cover + additive flash on top of shadow and balls. */
    for (int i = 0; i < count; i++) {
        const uint8_t *h = (const uint8_t *)hm + ZLP_HM_HOLE_BASE_OFF + (size_t)i * ZLP_HM_HOLE_STRIDE;
        int x        = *(const int *)(h + ZLP_HOLE_X_OFF);
        int y        = *(const int *)(h + ZLP_HOLE_Y_OFF);
        int raw_cel  = *(const int *)(h + ZLP_HOLE_CEL_OFF);
        int flash    = *(const int *)(h + ZLP_HOLE_FLASH_OFF);
        uint8_t mask = zlp_get_hole_mask(hm, i, h);
        float res    = zlp_get_hole_residual(hm, i, h);
        void *img    = zlp_get_cover_for_mask(mask);
        int cel      = zlp_compute_danger_cel(h, raw_cel);

        zlp_draw_hole_cover(graphics, img, x, y, cel, (double)res);

        if (flash > 0 && g_zlp.fn_set_colorize && g_zlp.fn_set_drawmode && g_zlp.fn_set_color) {
            uint32_t color_buf[4];
            if (flash > 255) flash = 255;
            color_buf[0] = (uint32_t)flash;
            color_buf[1] = (uint32_t)flash;
            color_buf[2] = (uint32_t)flash;
            color_buf[3] = 255u;
            g_zlp.fn_set_colorize(graphics, 1);
            g_zlp.fn_set_drawmode(graphics, 1); /* DRAWMODE_ADDITIVE */
            void *cp = g_zlp.fn_color_ctor
                ? g_zlp.fn_color_ctor(color_buf, flash, flash, flash)
                : (void *)color_buf;
            g_zlp.fn_set_color(graphics, cp);
            zlp_draw_hole_cover(graphics, img, x, y, cel, (double)res);
            g_zlp.fn_set_drawmode(graphics, 0); /* DRAWMODE_NORMAL */
            g_zlp.fn_set_colorize(graphics, 0);
        }
    }
}

/* ---------------- Hook handlers ---------------- */
static void __fastcall Hook_HoleMgrPlaceHole(void *hm, void *edx_unused, int curve_idx, int cx, int cy, float angle) {
    (void)edx_unused;
    int prev_count = hm ? *(const int *)((const uint8_t *)hm + ZLP_HM_COUNT_OFF) : 0;

    if (g_hk_placehole.trampoline) {
        ((ZLP_HoleMgrPlaceHoleFn)g_hk_placehole.trampoline)(hm, curve_idx, cx, cy, angle);
    }
    if (!g_zlp_active || !hm) return;

    int new_count = *(const int *)((const uint8_t *)hm + ZLP_HM_COUNT_OFF);
    if (new_count <= 0 || new_count > 16) return;

    int hole_idx = -1;
    if (curve_idx >= 0 && curve_idx < 3) {
        hole_idx = *(const int *)((const uint8_t *)hm + ZLP_HM_MAP_OFF + (size_t)curve_idx * 4u);
    } else if (g_zlp.pp_hole_img && *g_zlp.pp_hole_img) {
        void *hi = *g_zlp.pp_hole_img;
        int tx = cx - (*(const int *)((const uint8_t *)hi + ZLP_IMG_W_OFF)) / 2;
        int ty = cy - (*(const int *)((const uint8_t *)hi + ZLP_IMG_H_OFF)) / 2;
        int best_d2 = 0x7FFFFFFF;
        for (int i = 0; i < new_count; i++) {
            const uint8_t *h = (const uint8_t *)hm + ZLP_HM_HOLE_BASE_OFF + (size_t)i * ZLP_HM_HOLE_STRIDE;
            int dx = *(const int *)(h + ZLP_HOLE_X_OFF) - tx;
            int dy = *(const int *)(h + ZLP_HOLE_Y_OFF) - ty;
            int d2 = dx * dx + dy * dy;
            if (d2 < best_d2) {
                best_d2 = d2;
                hole_idx = i;
            }
        }
    }

    if (hole_idx >= 0 && hole_idx < 16) {
        float res = 0.0f;
        uint8_t bit = zlp_decompose_angle(angle, &res);
        uint8_t mask = 0;
        zlp_ensure_hm_cs();
        EnterCriticalSection(&g_zlp_hm_cs);
        ZlpHmSlot *s = zlp_get_or_alloc_hm_slot_locked(hm, prev_count == 0);
        s->masks[hole_idx] |= bit;
        s->res_sum[hole_idx] += res;
        s->res_cnt[hole_idx]++;
        mask = s->masks[hole_idx] & 0x0Fu;
        LeaveCriticalSection(&g_zlp_hm_cs);
        zlp_log("PlaceHole hm=%p curve=%d -> hole=%d raw_angle=%.3f (%.1f deg) dir=0x%X res=%.1f deg mask=0x%X (%s)",
                hm, curve_idx, hole_idx, (double)angle, (double)angle * (180.0 / (double)ZLP_PI),
                (unsigned)bit, (double)res * (180.0 / (double)ZLP_PI), (unsigned)mask,
                k_zlp_dir_tags[mask] ? k_zlp_dir_tags[mask] : "?");
    }
}

static void __fastcall Hook_HoleMgrDrawHole(void *hm, void *edx_unused, void *graphics, int idx) {
    (void)edx_unused;
    if (!g_zlp_active || !hm || !graphics) {
        if (g_hk_drawhole.trampoline) {
            ((ZLP_HoleMgrDrawHoleFn)g_hk_drawhole.trampoline)(hm, graphics, idx);
        }
        return;
    }

    const uint8_t *h = (const uint8_t *)hm + ZLP_HM_HOLE_BASE_OFF + (size_t)idx * ZLP_HM_HOLE_STRIDE;
    int x       = *(const int *)(h + ZLP_HOLE_X_OFF);
    int y       = *(const int *)(h + ZLP_HOLE_Y_OFF);
    int raw_cel = *(const int *)(h + ZLP_HOLE_CEL_OFF);
    float res   = zlp_get_hole_residual(hm, idx, h);

    if (g_zlp_defer_cover) {
        /* Gameplay: defer BOTH shadow and pyramid cover until after BallDrawer::Draw */
        g_zlp_has_deferred = 1;
        g_zlp_deferred_hm = hm;
        return;
    }

    zlp_draw_hole_shadow(graphics, x, y, (double)res);

    /* Non-playing states (Intro, Win, Transitions, Help, Credits):
     * draw directional pyramid cover immediately with continuous residual angle. */
    uint8_t mask = zlp_get_hole_mask(hm, idx, h);
    void *img    = zlp_get_cover_for_mask(mask);
    int cel      = zlp_compute_danger_cel(h, raw_cel);
    zlp_draw_hole_cover(graphics, img, x, y, cel, (double)res);
}

static void zlp_draw_transition_overlays(void *hm, void *graphics) {
    if (!hm || !graphics) return;
    /* State 1 (Level Intro, FUN_004263f0) already loops DrawPriority(0..9) right after
     * HoleMgr::Draw, so skip re-drawing pri 1..9 here to avoid double-blending. */
    if (g_zlp.pp_app && *g_zlp.pp_app) {
        uint8_t *board = zhu_app_board(*g_zlp.pp_app);
        uint32_t wb = zuma_abi_widget_bias();
        if (board && !IsBadReadPtr(board, 0x88u + wb)) {
            void *tr = *(void **)(board + 0x84u + wb);
            if (tr && !IsBadReadPtr(tr, 0x64) && *(const int *)((const uint8_t *)tr + 0x60) == 1) {
                return;
            }
        }
    }
    typedef void (__stdcall *ZprDrawRangeFn)(void *holemgr, void *graphics, int min_pri, int max_pri);
    static HMODULE s_hZpr = NULL;
    static ZprDrawRangeFn s_fn = NULL;
    static int s_checked = 0;
    if (!s_checked) {
        s_hZpr = GetModuleHandleA("zumapriority.dll");
        if (s_hZpr) {
            s_fn = (ZprDrawRangeFn)(void *)GetProcAddress(s_hZpr, "ZPR_DrawOverlaysRange");
        }
        s_checked = 1;
    } else if (s_hZpr && GetModuleHandleA("zumapriority.dll") == NULL) {
        s_hZpr = NULL;
        s_fn = NULL;
    }
    if (s_fn) {
        s_fn(hm, graphics, 1, 9);
    }
}

static void __fastcall Hook_HoleMgrDraw(void *hm, void *edx_unused, void *graphics) {
    (void)edx_unused;
    if (g_hk_holemgr_draw.trampoline) {
        ((ZLP_HoleMgrDrawFn)g_hk_holemgr_draw.trampoline)(hm, graphics);
    }
    if (!g_zlp_active || !hm || !graphics || !zlp_is_enabled_by_checker()) return;
    /* In non-gameplay states (Win/State 2, Stage Complete/State 3, Pause/State 4,
     * Next-Level Fade/State 5, Thumbnails), re-draw pri 1..9 cutouts/sprites on top
     * of the pyramid cover so pitcovers never float over foreground art. */
    zlp_draw_transition_overlays(hm, graphics);
}

static void __fastcall Hook_GameplayHoleMgrDraw(void *hm, void *edx_unused, void *graphics) {
    (void)edx_unused;
    if (!g_zlp_active || !hm || !graphics || !zlp_is_enabled_by_checker()) {
        if (g_zlp.fn_holemgr_draw) g_zlp.fn_holemgr_draw(hm, graphics);
        return;
    }

    /* Draw background first (identical to HoleMgr::Draw) */
    if (*((const uint8_t *)hm + ZLP_HM_IS_ANIM_BG_OFF) != 0) {
        if (g_zlp.fn_draw_anim_bg) g_zlp.fn_draw_anim_bg(hm, graphics);
    } else if (g_zlp.fn_draw_img) {
        void *bg_img = *(void *const *)((const uint8_t *)hm + ZLP_HM_BG_IMG_OFF);
        if (bg_img) g_zlp.fn_draw_img(graphics, bg_img, 0, 0);
    }

    /* Defer BOTH fixed-sun rotated PNG shadow and pyramid cover + flash until AFTER
     * BallDrawer::Draw so approaching balls darken naturally under the cast shadow. */
    int count = *(const int *)((const uint8_t *)hm + ZLP_HM_COUNT_OFF);
    if (count > 0 && count <= 16) {
        g_zlp_has_deferred = 1;
        g_zlp_deferred_hm = hm;
    }
}

/* Hook CurveMgr::DoPathSparkles for authentic Luxor intro starbursts & danger-warning trail */
static int __fastcall Hook_CurveMgrDoPathSparkles(void *cm, void *edx_unused, int startWP, int startDelay, uint8_t playSound) {
    (void)edx_unused;
    if (!g_zlp_active || !cm || !g_zlp.fn_wp_num_points || !g_zlp.fn_wp_get_point || !g_zlp.fn_add_sparkle) {
        return g_zlp.fn_do_path_sparkles ? g_zlp.fn_do_path_sparkles(cm, startWP, startDelay, playSound) : (startDelay + 60);
    }

    int num_pts = g_zlp.fn_wp_num_points(cm);
    if (num_pts <= 0 || startWP < 0) {
        return startDelay + 60;
    }

    uint8_t *cmb = (uint8_t *)cm;
    uint32_t wb = zuma_abi_widget_bias();
    void *board = *(void **)(cmb + 0x08u);
    void *sparkle_mgr = board ? *(void **)((uint8_t *)board + 0x7Cu + wb) : NULL;
    void *sound_mgr   = board ? *(void **)((uint8_t *)board + 0x80u + wb) : NULL;
    void *hole_mgr    = *(void **)(cmb + 0x18u);
    int curve_idx     = *(int *)(cmb + 0x1Cu);
    /* Caller 0x42839e (Intro): startWP == 0, playSound == 1.
     * Caller 0x414d64 (Danger Warning near pyramid): startWP > 0, playSound == 0. */
    int is_danger_warning = (startWP > 0 && !playSound) ? 1 : 0;

    int pan_int = (curve_idx == 0) ? -20 : 0;
    int is_left = ((curve_idx & 1) == 0);
    int delay = startDelay;
    int step = 0;

    for (int wp = startWP; wp < num_pts; wp += 11) {
        int px = 0, py = 0, pri = 0;
        g_zlp.fn_wp_get_point(cm, wp, &px, &py, &pri);

        if (sparkle_mgr) {
            if (!is_danger_warning) {
                /* Path Start (Level Intro): authentic Luxor warm golden-white starburst + soft drifting dust */
                uint32_t core_col = (step & 1) ? 0xFFD94Au : 0xFFF4A8u;
                g_zlp.fn_add_sparkle(sparkle_mgr, (float)px, (float)py, 0.0f, 0.0f, pri, 30, delay, core_col);
                if ((step & 1) == 0) {
                    float ox = zlp_rand_sym(5.5f);
                    float oy = zlp_rand_sym(5.5f);
                    float vx = zlp_rand_sym(0.14f);
                    float vy = zlp_rand_sym(0.14f);
                    g_zlp.fn_add_sparkle(sparkle_mgr, (float)px + ox, (float)py + oy, vx, vy, pri, 24, delay + 1, 0xFFE868u);
                }
            } else {
                /* Danger Warning near pyramid (0x414d64): fiery amber-red starbursts matching warning.psys,
                 * NO Golden Bonus Scarab and NO rainbow trail. */
                uint32_t warn_col = (step & 1) ? 0xFFCC30u : 0xFF6A20u;
                g_zlp.fn_add_sparkle(sparkle_mgr, (float)px, (float)py, 0.0f, 0.0f, pri, 28, delay, warn_col);
                if ((step & 1) == 0) {
                    float ox = zlp_rand_sym(4.5f);
                    float oy = zlp_rand_sym(4.5f);
                    float vx = zlp_rand_sym(0.12f);
                    float vy = zlp_rand_sym(0.12f);
                    g_zlp.fn_add_sparkle(sparkle_mgr, (float)px + ox, (float)py + oy, vx, vy, pri, 20, delay + 1, 0xFF6A20u);
                }
            }
        }

        if (playSound && sound_mgr && g_zlp.fn_add_sound && g_zlp.p_snd_trail_light && (step % 25) == 0) {
            if (is_left) {
                if (pan_int > -20) pan_int--;
            } else {
                if (pan_int < 0) pan_int++;
            }
            g_zlp.fn_add_sound(sound_mgr, *g_zlp.p_snd_trail_light, delay, 0, (float)pan_int * 0.8f);
        }

        delay++;
        step++;
    }

    if (playSound && sound_mgr && g_zlp.fn_add_sound && g_zlp.p_snd_trail_light_end) {
        g_zlp.fn_add_sound(sound_mgr, *g_zlp.p_snd_trail_light_end, delay, 0, 0.0f);
    }
    if (hole_mgr && g_zlp.fn_open_hole) {
        g_zlp.fn_open_hole(hole_mgr, curve_idx, delay);
    }
    return delay + 60;
}

static void __fastcall Hook_GameplayBallDrawerDraw(void *drawer, void *edx_unused, void *graphics, void *hm, void *cm) {
    (void)edx_unused;
    if (g_zlp.fn_balldrawer_draw) {
        g_zlp.fn_balldrawer_draw(drawer, graphics, hm, cm);
    }
    /* Fallback: if zumapriority.dll wasn't active/didn't already flush deferred covers,
     * draw them now right after balls finish drawing! */
    if (g_zlp_active && g_zlp_has_deferred) {
        ZLP_DrawDeferredHoleCovers(graphics, hm);
    }
}

/* ---------------- Dynamic AOB scanning & decoding ---------------- */
static int32_t rd_i32(const uint8_t *p) {
    int32_t v;
    memcpy(&v, p, 4);
    return v;
}

static uint32_t rd_u32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

static int zlp_get_text_section(uint8_t **out_base, size_t *out_size) {
    HMODULE hExe = GetModuleHandleA(NULL);
    if (!hExe) return 0;
    const uint8_t *base = (const uint8_t *)hExe;
    if (base[0] != 'M' || base[1] != 'Z') return 0;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (memcmp(sec[i].Name, ".text", 5) == 0) {
            *out_base = (uint8_t *)(base + sec[i].VirtualAddress);
            *out_size = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
            return 1;
        }
    }
    return 0;
}

static int zlp_decode_drawhole(const uint8_t *fn) {
    /*
     * Expected structure of HoleMgr::DrawHole (VC70 & VC80):
     *   - 8B 0D/A1/15 <IMAGE_HOLE_COVER> (first global deref before divide by +0x0C)
     *   - 8B 0D/A1 <gSexyAppBase> + E8 <Is3DAccelerated>
     *   - 2D branch:
     *       mov reg, [IMAGE_HOLE]; push; push; push; mov ecx, edi; call DrawImage
     *       ... mov reg, [IMAGE_HOLE_COVER]; ... call DrawImageCel
     *   - 3D branch:
     *       mov reg, [IMAGE_HOLE]; ... call DrawImageRotated
     *       ... mov reg, [IMAGE_HOLE_COVER]; ... call DrawImageRotated
     */
    const uint8_t *p = fn;
    const uint8_t *end = fn + 0xE8;
    int e8_count = 0;
    void *e8_targets[8];
    memset(e8_targets, 0, sizeof(e8_targets));

    while (p < end) {
        if (*p == 0xC2 && p[1] == 0x08 && p[2] == 0x00) {
            /* Hit second ret 8 -> end of function (first ret 8 is after 2D branch with e8_count==3) */
            if (e8_count >= 4) break;
        }
        if (*p == 0x8B && (p[1] == 0x0D || p[1] == 0x15 || p[1] == 0x1D || p[1] == 0x35)) {
            void **pp = (void **)(uintptr_t)rd_u32(p + 2);
            if (!g_zlp.pp_hole_cover_img) g_zlp.pp_hole_cover_img = pp;
            else if (!g_zlp.pp_app && e8_count == 0) g_zlp.pp_app = pp;
            else if (!g_zlp.pp_hole_img && e8_count == 1) g_zlp.pp_hole_img = pp;
            p += 6;
            continue;
        }
        if (*p == 0xA1) {
            void **pp = (void **)(uintptr_t)rd_u32(p + 1);
            if (!g_zlp.pp_hole_cover_img) g_zlp.pp_hole_cover_img = pp;
            else if (!g_zlp.pp_app && e8_count == 0) g_zlp.pp_app = pp;
            else if (!g_zlp.pp_hole_img && e8_count == 1) g_zlp.pp_hole_img = pp;
            p += 5;
            continue;
        }
        if (*p == 0xE8 && p + 5 <= end) {
            int32_t rel = rd_i32(p + 1);
            if (e8_count < 8) e8_targets[e8_count++] = (void *)(p + 5 + rel);
            p += 5;
            continue;
        }
        size_t l = zhu_x86_insn_len(p);
        if (l == 0) l = 1;
        p += l;
    }

    if (e8_count < 4) {
        zlp_log("decode_drawhole FAILED: e8_count=%d", e8_count);
        return 0;
    }

    g_zlp.fn_is_3d    = (ZLP_Is3DFn)e8_targets[0];
    g_zlp.fn_draw_img = (ZLP_DrawImageFn)e8_targets[1];
    g_zlp.fn_draw_cel = (ZLP_DrawImageCelFn)e8_targets[2];
    g_zlp.fn_draw_rot = (ZLP_DrawImageRotFn)e8_targets[3];

    if (!g_zlp.pp_hole_img || !g_zlp.pp_hole_cover_img || !g_zlp.pp_app) {
        zlp_log("decode_drawhole FAILED: imgs=%p/%p app=%p",
                g_zlp.pp_hole_img, g_zlp.pp_hole_cover_img, g_zlp.pp_app);
        return 0;
    }
    return 1;
}

static int zlp_fn_has_ret_imm16(const uint8_t *code, int max_len, uint16_t imm) {
    if (!code || IsBadReadPtr(code, (size_t)max_len)) return 0;
    for (int k = 0; k + 3 <= max_len; ++k) {
        if (code[k] == 0xC2 && code[k + 1] == (uint8_t)(imm & 0xFFu) &&
            code[k + 2] == (uint8_t)((imm >> 8) & 0xFFu)) {
            return 1;
        }
    }
    return 0;
}

static int zlp_is_set_drawmode_fn(const uint8_t *code) {
    if (!zlp_fn_has_ret_imm16(code, 24, 4)) return 0;
    for (int k = 0; k + 3 <= 20; ++k) {
        if ((code[k] == 0x89 && (code[k + 1] == 0x41 || code[k + 1] == 0x51) && code[k + 2] == 0x44)) {
            return 1;
        }
    }
    return 0;
}

static int zlp_is_set_colorize_fn(const uint8_t *code) {
    if (!zlp_fn_has_ret_imm16(code, 24, 4)) return 0;
    for (int k = 0; k + 3 <= 20; ++k) {
        if ((code[k] == 0x88 && (code[k + 1] == 0x41 || code[k + 1] == 0x51) && code[k + 2] == 0x48)) {
            return 1;
        }
    }
    return 0;
}

static int zlp_is_set_color_fn(const uint8_t *code) {
    if (!zlp_fn_has_ret_imm16(code, 48, 4)) return 0;
    int has_add_ecx_20 = 0;
    int has_wr_20 = 0, has_wr_2c = 0;
    for (int k = 0; k + 3 <= 44; ++k) {
        if (code[k] == 0x83 && code[k + 1] == 0xC1 && code[k + 2] == 0x20) has_add_ecx_20 = 1;
        if (code[k] == 0x89 && (code[k + 1] & 0xC7) == 0x41) {
            if (code[k + 2] == 0x20) has_wr_20 = 1;
            if (code[k + 2] == 0x2C) has_wr_2c = 1;
        }
    }
    return (has_add_ecx_20 || (has_wr_20 && has_wr_2c)) ? 1 : 0;
}

static int zlp_is_color_ctor_fn(const uint8_t *code) {
    if (!zlp_fn_has_ret_imm16(code, 48, 12)) return 0;
    for (int k = 0; k + 7 <= 44; ++k) {
        if (code[k] == 0xC7 &&
            (code[k + 1] == 0x40 || code[k + 1] == 0x41 || code[k + 1] == 0x46) &&
            code[k + 2] == 0x0C &&
            code[k + 3] == 0xFF && code[k + 4] == 0x00 &&
            code[k + 5] == 0x00 && code[k + 6] == 0x00) {
            return 1;
        }
    }
    return 0;
}

static int zlp_decode_holemgr_draw(const uint8_t *fn) {
    const uint8_t *p = fn;
    const uint8_t *end = fn + 0xB8;
    void *e8_targets[16];
    int e8_count = 0;

    while (p < end) {
        if (*p == 0xC2 && p[1] == 0x04 && p[2] == 0x00) break;
        if (*p == 0xE8 && p + 5 <= end) {
            if (e8_count < 16) e8_targets[e8_count++] = (void *)(p + 5 + rd_i32(p + 1));
            p += 5;
            continue;
        }
        size_t l = zhu_x86_insn_len(p);
        if (l == 0) l = 1;
        p += l;
    }

    /* Classify callees by machine-code signature rather than hardcoded array indices:
     * static binary patchers (e.g. .zcm/.zres code caves at 0x407290) replace one or
     * more E8 calls with E9 jumps, shifting subsequent e8_targets indices! */
    if (e8_count < 5) {
        zlp_log("decode_holemgr_draw FAILED: e8_count=%d", e8_count);
        return 0;
    }
    g_zlp.fn_draw_anim_bg = NULL;
    g_zlp.fn_set_drawmode = NULL;
    g_zlp.fn_set_colorize = NULL;
    g_zlp.fn_color_ctor   = NULL;
    g_zlp.fn_set_color    = NULL;

    for (int i = 0; i < e8_count; ++i) {
        void *t = e8_targets[i];
        if (!t || t == (void *)g_zlp.fn_holemgr_drawhole || t == (void *)g_zlp.fn_draw_img) {
            continue;
        }
        const uint8_t *code = (const uint8_t *)t;
        if (!g_zlp.fn_set_drawmode && zlp_is_set_drawmode_fn(code)) {
            g_zlp.fn_set_drawmode = (ZLP_SetBoolFn)t;
        } else if (!g_zlp.fn_set_colorize && zlp_is_set_colorize_fn(code)) {
            g_zlp.fn_set_colorize = (ZLP_SetBoolFn)t;
        } else if (!g_zlp.fn_color_ctor && zlp_is_color_ctor_fn(code)) {
            g_zlp.fn_color_ctor = (ZLP_ColorCtorFn)t;
        } else if (!g_zlp.fn_set_color && zlp_is_set_color_fn(code)) {
            g_zlp.fn_set_color = (ZLP_SetColorFn)t;
        } else if (i == 0 && !g_zlp.fn_draw_anim_bg) {
            g_zlp.fn_draw_anim_bg = (ZLP_HoleMgrDrawAnimBgFn)t;
        }
    }

    zlp_log("decode_holemgr_draw (e8=%d): anim_bg=%p drawmode=%p colorize=%p color_ctor=%p set_color=%p",
            e8_count,
            (void *)g_zlp.fn_draw_anim_bg,
            (void *)g_zlp.fn_set_drawmode,
            (void *)g_zlp.fn_set_colorize,
            (void *)g_zlp.fn_color_ctor,
            (void *)g_zlp.fn_set_color);

    if (!g_zlp.fn_set_drawmode || !g_zlp.fn_set_colorize || !g_zlp.fn_set_color) {
        zlp_log("decode_holemgr_draw WARN: incomplete Graphics helpers (flash pass disabled safely)");
        g_zlp.fn_set_drawmode = NULL;
        g_zlp.fn_set_colorize = NULL;
        g_zlp.fn_color_ctor   = NULL;
        g_zlp.fn_set_color    = NULL;
    }
    return 1;
}

static int zlp_patch_e8_call(uint8_t *site, void *new_target, ZLP_CallPatch *out_rec) {
    if (!site || site[0] != 0xE8) return 0;
    DWORD old = 0;
    if (!VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &old)) return 0;
    out_rec->site = site;
    out_rec->orig_rel = rd_i32(site + 1);
    int32_t new_rel = (int32_t)((uintptr_t)new_target - ((uintptr_t)site + 5));
    memcpy(site + 1, &new_rel, 4);
    VirtualProtect(site, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, 5);
    return 1;
}

static void zlp_restore_call_patches(ZLP_CallPatch *list, int count) {
    for (int i = 0; i < count; i++) {
        uint8_t *site = list[i].site;
        DWORD old = 0;
        if (site && VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(site + 1, &list[i].orig_rel, 4);
            VirtualProtect(site, 5, old, &old);
            FlushInstructionCache(GetCurrentProcess(), site, 5);
        }
    }
}

static int zlp_install_hooks(void) {
    uint8_t *text_base = NULL;
    size_t text_size = 0;
    if (!zlp_get_text_section(&text_base, &text_size)) {
        zlp_log("ABORT: .text section not found");
        return 0;
    }

    const int vc80 = zuma_abi_is_vc80();

    /* 1. Locate HoleMgr::DrawHole */
    uint8_t *pDrawHoleHit = NULL;
    if (vc80) {
        pDrawHoleHit = (uint8_t *)zhu_find_unique_pattern(
            "55 8B EC 83 EC 10 8B 45 0C 8D 14 C5 00 00 00 00 2B D0 56 8D B4 D1 84 00 00 00",
            "HoleMgr::DrawHole (VC80)", zlp_log);
    } else {
        pDrawHoleHit = (uint8_t *)zhu_find_unique_pattern(
            "8B 45 0C 6B C0 38 56 8D B4 08 84 00 00 00",
            "HoleMgr::DrawHole", zlp_log);
        if (!pDrawHoleHit) {
            pDrawHoleHit = (uint8_t *)zhu_find_first_pattern(
                "6B C0 38 56 8D B4 08 84 00 00 00",
                "HoleMgr::DrawHole (alt)", zlp_log);
        }
    }
    if (!pDrawHoleHit) {
        zlp_log("ABORT: HoleMgr::DrawHole not found");
        return 0;
    }
    uint8_t *pDrawHole = NULL;
    for (int back = 0; back <= 16; back++) {
        if (pDrawHoleHit - back >= text_base &&
            pDrawHoleHit[-back] == 0x55 &&
            pDrawHoleHit[-back + 1] == 0x8B &&
            pDrawHoleHit[-back + 2] == 0xEC) {
            pDrawHole = pDrawHoleHit - back;
            break;
        }
    }
    if (!pDrawHole) {
        zlp_log("ABORT: HoleMgr::DrawHole prologue not found");
        return 0;
    }
    g_zlp.fn_holemgr_drawhole = (ZLP_HoleMgrDrawHoleFn)pDrawHole;

    /* 2. Locate HoleMgr::Draw */
    uint8_t *pDraw = (uint8_t *)zhu_find_unique_pattern(
        vc80 ? "55 8B EC 83 EC 10 53 56 8B 75 08 57 8B F9 80 7F 59 00 74 08"
             : "55 8B EC 83 EC 10 53 56 8B 75 08 57 8B F9 8A 47 59",
        vc80 ? "HoleMgr::Draw (VC80)" : "HoleMgr::Draw", zlp_log);
    if (!pDraw) {
        zlp_log("ABORT: HoleMgr::Draw not found");
        return 0;
    }
    g_zlp.fn_holemgr_draw = (ZLP_HoleMgrDrawFn)pDraw;

    if (!zlp_decode_drawhole(pDrawHole) || !zlp_decode_holemgr_draw(pDraw)) {
        return 0;
    }

    /* 3. Find gameplay call sites to HoleMgr::Draw:
     *    In BOTH Board::DrawPlaying (FUN_00409360) and TransitionMgr::DrawSkullDefeat
     *    (FUN_00426260, State 6 per Rule 13.4), `call HoleMgr::Draw` is followed within
     *    16 bytes by `mov ecx, <global_drawer>; call BallDrawer::Reset`.
     *    Signature: E8 <HoleMgr::Draw> B9 <imm32> E8 <BallDrawer::Reset> */
    uintptr_t hm_draw_va = (uintptr_t)pDraw;
    uintptr_t bd_reset_va = 0;
    for (size_t i = 0; i + 15 <= text_size; i++) {
        uint8_t *cur = text_base + i;
        if (cur[0] == 0xE8 && cur[5] == 0xB9 && cur[10] == 0xE8) {
            uintptr_t dst = (uintptr_t)(cur + 5) + (uintptr_t)(intptr_t)rd_i32(cur + 1);
            if (dst == hm_draw_va) {
                bd_reset_va = (uintptr_t)(cur + 15) + (uintptr_t)(intptr_t)rd_i32(cur + 11);
                if (g_hm_draw_patch_cnt < ZLP_MAX_CALL_PATCHES) {
                    ZLP_CallPatch rec;
                    if (zlp_patch_e8_call(cur, (void *)Hook_GameplayHoleMgrDraw, &rec)) {
                        g_hm_draw_patches[g_hm_draw_patch_cnt++] = rec;
                        zlp_log("Patched gameplay HoleMgr::Draw call @ %p", cur);
                    }
                }
            }
        }
    }
    if (g_hm_draw_patch_cnt == 0) {
        zlp_log("ABORT: no gameplay HoleMgr::Draw sites matched");
        return 0;
    }

    /* 4. Patch the matching fallback BallDrawer::Draw calls within ~0x80 bytes after each site */
    for (int s = 0; s < g_hm_draw_patch_cnt; s++) {
        uint8_t *base = g_hm_draw_patches[s].site;
        uint32_t drawer_addr = rd_u32(base + 6);
        for (size_t off = 16; off + 10 < 0x90; off++) {
            uint8_t *p = base + off;
            if (p[0] == 0xB9 && rd_u32(p + 1) == drawer_addr && p[5] == 0xE8) {
                void *bd_draw = (void *)((uintptr_t)(p + 10) + (uintptr_t)(intptr_t)rd_i32(p + 6));
                if (!g_zlp.fn_balldrawer_draw) {
                    g_zlp.fn_balldrawer_draw = (ZLP_BallDrawerDrawFn)bd_draw;
                }
                if (g_bd_draw_patch_cnt < ZLP_MAX_CALL_PATCHES) {
                    ZLP_CallPatch rec;
                    if (zlp_patch_e8_call(p + 5, (void *)Hook_GameplayBallDrawerDraw, &rec)) {
                        g_bd_draw_patches[g_bd_draw_patch_cnt++] = rec;
                        zlp_log("Patched fallback BallDrawer::Draw call @ %p -> %p", p + 5, bd_draw);
                    }
                }
                break;
            }
        }
    }
    (void)bd_reset_va;

    /* 5. Hook HoleMgr::DrawHole for upright non-playing states too, and HoleMgr::Draw
     *    so pri 1..9 cutouts/sprites always cover pitcovers during transitions. */
    if (zhu_install_trampoline(&g_hk_drawhole, pDrawHole, 6, (void *)Hook_HoleMgrDrawHole, "HoleMgr::DrawHole", zlp_log)) {
        g_hk_drawhole_ok = 1;
    }
    if (zhu_install_trampoline(&g_hk_holemgr_draw, pDraw, 6, (void *)Hook_HoleMgrDraw, "HoleMgr::Draw", zlp_log)) {
        g_hk_holemgr_draw_ok = 1;
    }

    /* 6. Locate & hook HoleMgr::PlaceHole (FUN_00402860) dynamically for multi-curve directional bitmasks */
    uint8_t *pPlaceHole = NULL;
    for (size_t i = 0; i + 8 <= text_size; i++) {
        uint8_t *cur = text_base + i;
        /* Match cmp reg/eax, 0x190 (400 squared-distance merge threshold) */
        int hit_400 = (cur[0] == 0x3D && rd_u32(cur + 1) == 400u) ||
                      (cur[0] == 0x81 && cur[1] >= 0xF8 && cur[1] <= 0xFF && rd_u32(cur + 2) == 400u);
        if (!hit_400) continue;
        /* Walk backwards up to 0xA8 bytes looking for prologue `55 8B EC` whose body references IMAGE_HOLE and `sar eax, 1` (D1 F8) */
        for (size_t back = 0x40; back <= 0xB8 && back <= i; back++) {
            uint8_t *cand = cur - back;
            if (cand[0] == 0x55 && cand[1] == 0x8B && cand[2] == 0xEC) {
                int has_img = 0, has_div2 = 0;
                uint32_t img_va = (uint32_t)(uintptr_t)g_zlp.pp_hole_img;
                for (size_t k = 0; k + 4 <= back; k++) {
                    if (rd_u32(cand + k) == img_va) has_img = 1;
                    if (cand[k] == 0xD1 && cand[k + 1] == 0xF8) has_div2 = 1;
                }
                if (has_img && has_div2) {
                    pPlaceHole = cand;
                    break;
                }
            }
        }
        if (pPlaceHole) break;
    }
    if (!pPlaceHole) {
        if (vc80) {
            pPlaceHole = (uint8_t *)zhu_find_first_pattern(
                zuma_abi_is_steam()
                    ? "55 8B EC 51 D9 EE 56 8B 35 ?? ?? ?? ?? D9 45 14 8B 46 24"
                    : "55 8B EC D9 EE 56 8B 35 ?? ?? ?? ?? D9 45 14 8B 46 24",
                "HoleMgr::PlaceHole (VC80)", zlp_log);
            if (!pPlaceHole) {
                uint8_t *body = (uint8_t *)zhu_find_first_pattern(
                    "56 8B 35 ?? ?? ?? ?? D9 45 14 8B 46 24",
                    "HoleMgr::PlaceHole body (VC80)", zlp_log);
                if (body && body >= text_base + 7 && body < text_base + text_size) {
                    if (body[-6] == 0xE9u || (body[-6] == 0x55u && body[-5] == 0x8Bu && body[-4] == 0xECu)) {
                        pPlaceHole = body - 6;
                    } else if (body[-7] == 0xE9u || (body[-7] == 0x55u && body[-6] == 0x8Bu && body[-5] == 0xECu)) {
                        pPlaceHole = body - 7;
                    }
                }
            }
        } else {
            /* STAGE2_HOLE_HOOK3 patches bytes 0..5 with E9 <rel32> 90; match intact body at +6 first */
            uint8_t *body = (uint8_t *)zhu_find_first_pattern(
                "56 8B 35 ?? ?? ?? ?? D8 15 ?? ?? ?? ?? 8B 46 04",
                "HoleMgr::PlaceHole body (VC70)", zlp_log);
            if (body && body >= text_base + 6 && body < text_base + text_size &&
                (body[-6] == 0xE9u || (body[-6] == 0x55u && body[-5] == 0x8Bu && body[-4] == 0xECu))) {
                pPlaceHole = body - 6;
            } else {
                pPlaceHole = (uint8_t *)zhu_find_first_pattern(
                    "55 8B EC D9 45 14 56 8B 35 ?? ?? ?? ?? D8 15",
                    "HoleMgr::PlaceHole (VC70 fallback)", zlp_log);
            }
        }
    }
    if (pPlaceHole) {
        g_zlp.fn_holemgr_placehole = (ZLP_HoleMgrPlaceHoleFn)pPlaceHole;
        size_t ph_steal = zhu_calc_steal_len(pPlaceHole, 5);
        if (ph_steal < 5) ph_steal = 6;
        if (zhu_install_trampoline(&g_hk_placehole, pPlaceHole, ph_steal, (void *)Hook_HoleMgrPlaceHole, "HoleMgr::PlaceHole", zlp_log)) {
            g_hk_placehole_ok = 1;
        }
    } else {
        zlp_log("WARN: HoleMgr::PlaceHole not found -- falling back to single-angle mode");
    }

    /* Hook CurveMgr::DoPathSparkles for authentic Luxor intro starbursts & win Bonus Scarab rainbow trail */
    {
        uint8_t *pSparkles = (uint8_t *)zhu_find_unique_pattern(
            vc80 ? "55 8B EC 83 EC 18 8B 45 08 53 56 57 8B F1 89 45 FC E8 ?? ?? ?? ?? 8A 5E 1C"
                 : "55 8B EC 83 EC 14 53 8B 5D 08 56 57 8B F1 E8 ?? ?? ?? ?? 8A 4E 1C",
            vc80 ? "CurveMgr::DoPathSparkles (VC80)" : "CurveMgr::DoPathSparkles", zlp_log);
        if (pSparkles) {
            /* Decode 5 internal E8 call targets & 2 sound ID globals dynamically (zero hardcoded addresses) */
            int ok_dec = 1;
            const uint8_t *c_num  = pSparkles + (vc80 ? 0x11u : 0x0Eu);
            const uint8_t *c_pt   = pSparkles + (vc80 ? 0x55u : 0x51u);
            const uint8_t *c_add  = pSparkles + (vc80 ? 0x89u : 0x7Cu);
            const uint8_t *m_snd1 = pSparkles + (vc80 ? 0xC0u : 0xB7u);
            const uint8_t *c_snd  = pSparkles + (vc80 ? 0xE3u : 0xD4u);
            const uint8_t *m_snd2 = pSparkles + (vc80 ? 0x110u : 0xF6u);
            const uint8_t *c_hol  = pSparkles + (vc80 ? 0x12Du : 0x118u);
            if (c_num[0] == 0xE8 && c_pt[0] == 0xE8 && c_add[0] == 0xE8 && c_snd[0] == 0xE8 && c_hol[0] == 0xE8 &&
                m_snd1[0] == 0x8B && m_snd1[1] == 0x15 && m_snd2[0] == 0x8B && m_snd2[1] == 0x0D) {
                g_zlp.fn_wp_num_points = (ZLP_WpNumPointsFn)(c_num + 5 + rd_i32(c_num + 1));
                g_zlp.fn_wp_get_point  = (ZLP_WpGetPointFn)(c_pt + 5 + rd_i32(c_pt + 1));
                g_zlp.fn_add_sparkle   = (ZLP_AddSparkleFn)(c_add + 5 + rd_i32(c_add + 1));
                g_zlp.fn_add_sound     = (ZLP_AddSoundFn)(c_snd + 5 + rd_i32(c_snd + 1));
                g_zlp.fn_open_hole     = (ZLP_OpenHoleFn)(c_hol + 5 + rd_i32(c_hol + 1));
                g_zlp.p_snd_trail_light     = (int *)(uintptr_t)rd_i32(m_snd1 + 2);
                g_zlp.p_snd_trail_light_end = (int *)(uintptr_t)rd_i32(m_snd2 + 2);
                g_zlp.fn_do_path_sparkles   = (ZLP_DoPathSparklesFn)pSparkles;
                if (zhu_install_trampoline(&g_hk_pathsparkles, pSparkles, 6, (void *)Hook_CurveMgrDoPathSparkles,
                                           "CurveMgr::DoPathSparkles", zlp_log)) {
                    g_hk_pathsparkles_ok = 1;
                }
            } else {
                ok_dec = 0;
            }
            if (!ok_dec) {
                zlp_log("WARN: CurveMgr::DoPathSparkles layout mismatch -- keeping vanilla trail");
            }
        } else {
            zlp_log("WARN: CurveMgr::DoPathSparkles not found -- keeping vanilla trail");
        }
    }

    InterlockedExchange(&g_zlp_active, 1);
    zlp_log("zumaluxorport.dll active! hm_sites=%d bd_sites=%d drawhole_hk=%d placehole_hk=%d sparkles_hk=%d img_hole=%p img_cover=%p",
            g_hm_draw_patch_cnt, g_bd_draw_patch_cnt, g_hk_drawhole_ok, g_hk_placehole_ok, g_hk_pathsparkles_ok,
            g_zlp.pp_hole_img, g_zlp.pp_hole_cover_img);
    return 1;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        InitializeCriticalSection(&g_zlp_log_cs);
        g_zlp_log_init = 1;
        zlp_ensure_hm_cs();
        /* Install synchronously inside DllMain? Check if PE patches are already done:
         * Wait briefly on init thread? Actually sidecars load during .zldr BEFORE WinMain,
         * so synchronous install is race-free with the very first frame! */
        if (zlp_is_enabled_by_checker()) {
            zlp_install_hooks();
        } else {
            zlp_log("zumaluxorport.dll disabled by checker -- hooks skipped");
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        InterlockedExchange(&g_zlp_active, 0);
        if (g_hk_pathsparkles_ok) {
            zhu_uninstall_trampoline(&g_hk_pathsparkles);
            g_hk_pathsparkles_ok = 0;
        }
        if (g_hk_placehole_ok) {
            zhu_uninstall_trampoline(&g_hk_placehole);
            g_hk_placehole_ok = 0;
        }
        if (g_hk_holemgr_draw_ok) {
            zhu_uninstall_trampoline(&g_hk_holemgr_draw);
            g_hk_holemgr_draw_ok = 0;
        }
        if (g_hk_drawhole_ok) {
            zhu_uninstall_trampoline(&g_hk_drawhole);
            g_hk_drawhole_ok = 0;
        }
        zlp_restore_call_patches(g_bd_draw_patches, g_bd_draw_patch_cnt);
        zlp_restore_call_patches(g_hm_draw_patches, g_hm_draw_patch_cnt);
        g_bd_draw_patch_cnt = 0;
        g_hm_draw_patch_cnt = 0;
        if (g_zlp_hm_cs_init == 2) {
            DeleteCriticalSection(&g_zlp_hm_cs);
            InterlockedExchange(&g_zlp_hm_cs_init, 0);
        }
        if (g_zlp_log_init) {
            DeleteCriticalSection(&g_zlp_log_cs);
            g_zlp_log_init = 0;
        }
    }
    return TRUE;
}
