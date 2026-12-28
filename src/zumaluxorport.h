#ifndef ZUMALUXORPORT_H
#define ZUMALUXORPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#  ifdef ZUMALUXORPORT_EXPORTS
#    define ZLP_API __declspec(dllexport) __cdecl
#  else
#    define ZLP_API __declspec(dllimport) __cdecl
#  endif
#else
#  define ZLP_API
#endif

/* Returns 1 when zumaluxorport.dll hooks are active (0 if disabled or failed). */
int ZLP_API ZLP_IsActive(void);

/* Draws deferred Luxor pyramid hole covers (IMAGE_HOLE_COVER) on top of balls.
 * Called by zumapriority.dll inside DrawExtDrawer (or internally via fallback
 * hook right after BallDrawer::Draw if zumapriority.dll is disabled).
 */
void ZLP_API ZLP_DrawDeferredHoleCovers(void *graphics, void *holemgr);

#ifdef __cplusplus
}
#endif

#endif /* ZUMALUXORPORT_H */
