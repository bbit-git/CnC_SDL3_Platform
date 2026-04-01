/*
 * sdl3_present.h — Framebuffer presentation (8-bit indexed → SDL texture).
 */
#ifndef SDL3_PRESENT_H
#define SDL3_PRESENT_H

void TD_SDL_Present(void);
void Shake_Screen(int shakes);

/* Buffer management — called by init/switch_resolution */
void Present_Ensure_Buffer(int w, int h);
void Present_Shutdown(void);

#endif /* SDL3_PRESENT_H */
