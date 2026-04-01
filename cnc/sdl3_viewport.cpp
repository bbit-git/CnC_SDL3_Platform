/*
 * sdl3_viewport.cpp — Resolution and viewport computation.
 *
 * Determines game buffer dimensions based on display geometry.
 * All modes keep height fixed (400 or 200) and vary width to
 * match the target aspect ratio.
 */

#include "sdl3_viewport.h"
#include <cstdio>
#include <climits>

#ifdef __ANDROID__
#include <android/log.h>
#define VP_LOG(...) __android_log_print(ANDROID_LOG_INFO, "viewport", __VA_ARGS__)
#else
#define VP_LOG(...) fprintf(stderr, __VA_ARGS__)
#endif

/* ---------------- helpers ---------------- */

static int width_for_aspect(int game_h, int disp_w, int disp_h) {
    if (disp_w <= 0 || disp_h <= 0) return 640;
    int w = (game_h * disp_w + disp_h / 2) / disp_h;
    w = (w + 1) & ~1; /* round to even */
    return (w < 640) ? 640 : w;
}

/* ---------------- strategies ---------------- */

static ViewportSize compute_dynamic(SDL_Window* win) {
    int dw = 0, dh = 0;

#ifdef __ANDROID__
    if (win) {
        SDL_Rect safe;
        if (SDL_GetWindowSafeArea(win, &safe) && safe.w > 0 && safe.h > 0) {
            dw = safe.w;
            dh = safe.h;
        }
    }
#else
    SDL_DisplayID disp = win ? SDL_GetDisplayForWindow(win) : SDL_GetPrimaryDisplay();
    if (!disp) disp = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* dm = SDL_GetDesktopDisplayMode(disp);
    if (dm) { dw = dm->w; dh = dm->h; }
    (void)win;
#endif

    return { width_for_aspect(400, dw, dh), 400 };
}

static ViewportSize compute_multi() {
    SDL_Rect bounds;
    if (Viewport_Get_Desktop_Bounds(&bounds)) {
        return { width_for_aspect(400, bounds.w, bounds.h), 400 };
    }
    return { 640, 400 };
}

/* ---------------- public API ---------------- */

ViewportSize Viewport_Compute(ViewportMode mode, SDL_Window* win) {
    switch (mode) {
        case VP_LEGACY:  return { 320, 200 };
        case VP_HIGH:    return { 640, 400 };
        case VP_MULTI:   return compute_multi();
        case VP_DYNAMIC:
        default:         return compute_dynamic(win);
    }
}

bool Viewport_Get_Desktop_Bounds(SDL_Rect* bounds) {
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    if (!displays || count <= 0) return false;

    int min_x = INT_MAX, min_y = INT_MAX;
    int max_x = INT_MIN, max_y = INT_MIN;

    for (int i = 0; i < count; i++) {
        SDL_Rect r;
        if (SDL_GetDisplayBounds(displays[i], &r)) {
            if (r.x < min_x) min_x = r.x;
            if (r.y < min_y) min_y = r.y;
            if (r.x + r.w > max_x) max_x = r.x + r.w;
            if (r.y + r.h > max_y) max_y = r.y + r.h;
        }
    }
    SDL_free(displays);

    if (min_x >= max_x || min_y >= max_y) return false;

    bounds->x = min_x;
    bounds->y = min_y;
    bounds->w = max_x - min_x;
    bounds->h = max_y - min_y;

    static bool logged = false;
    if (count > 1 && !logged) {
        VP_LOG("Multi-monitor: %d displays, desktop %dx%d at (%d,%d)\n",
               count, bounds->w, bounds->h, bounds->x, bounds->y);
        logged = true;
    }
    return true;
}

const char* Viewport_Mode_Name(ViewportMode mode) {
    switch (mode) {
        case VP_DYNAMIC: return "dynamic";
        case VP_HIGH:    return "high";
        case VP_LEGACY:  return "legacy";
        case VP_MULTI:   return "multi";
        default:         return "unknown";
    }
}
