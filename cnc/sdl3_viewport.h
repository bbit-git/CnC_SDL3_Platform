/*
 * sdl3_viewport.h — Resolution and viewport computation.
 *
 * Computes game buffer dimensions from display geometry.
 * Height is always 400 (or 200 for legacy), width adapts to
 * the display aspect ratio.
 */
#ifndef SDL3_VIEWPORT_H
#define SDL3_VIEWPORT_H

#include <SDL3/SDL.h>

/* Resolution modes */
enum ViewportMode {
    VP_DYNAMIC = 0,   /* Match current display aspect ratio       */
    VP_HIGH    = 1,   /* Locked 640x400                           */
    VP_LEGACY  = 2,   /* Locked 320x200                           */
    VP_MULTI   = 3,   /* Span all displays (bounding box layout)  */
};

/* Result of viewport computation */
struct ViewportSize {
    int w;
    int h;
};

/*
 * Compute game buffer dimensions for a given mode.
 * For VP_DYNAMIC on Android, pass the created fullscreen window
 * so the safe area can be queried. Otherwise pass nullptr.
 */
ViewportSize Viewport_Compute(ViewportMode mode, SDL_Window* win);

/*
 * Get the bounding box of all displays (desktop coordinate space).
 * Returns true if at least one display was found.
 * Used by VP_MULTI to position a spanning borderless window.
 */
bool Viewport_Get_Desktop_Bounds(SDL_Rect* bounds);

/*
 * Return human-readable name for a viewport mode.
 */
const char* Viewport_Mode_Name(ViewportMode mode);

#endif /* SDL3_VIEWPORT_H */
