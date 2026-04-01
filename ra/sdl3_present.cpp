/*
 * sdl3_present.cpp — Framebuffer presentation.
 *
 * Converts the engine's 8-bit indexed VisiblePage through the VGA palette
 * into an RGBA SDL texture, composites the mouse cursor (desktop), and
 * presents to the window.  Also handles screen shake.
 */

#include <SDL3/SDL.h>
#include "function.h"
#include "sdl3_present.h"

/* SDL objects owned by sdl3_entry.cpp */
extern SDL_Renderer* g_renderer;
extern SDL_Texture*  g_texture;

/* ---- RGBA conversion buffer ---- */

static uint32_t* g_rgba_buffer = nullptr;
static int       g_rgba_buffer_size = 0; /* in uint32_t elements */

void Present_Ensure_Buffer(int w, int h) {
    int needed = w * h;
    if (g_rgba_buffer && g_rgba_buffer_size >= needed) return;
    free(g_rgba_buffer);
    g_rgba_buffer = (uint32_t*)malloc(needed * sizeof(uint32_t));
    g_rgba_buffer_size = needed;
}

void Present_Shutdown(void) {
    free(g_rgba_buffer);
    g_rgba_buffer = nullptr;
    g_rgba_buffer_size = 0;
}

/* ---- Palette LUT ---- */

static uint32_t            g_pal_lut[256];
static const unsigned char* g_pal_lut_source = nullptr;
static uint32_t            g_pal_lut_hash = 0;

static void rebuild_pal_lut(const unsigned char* pal) {
    for (int i = 0; i < 256; i++) {
        unsigned char r = pal[i * 3 + 0] << 2;
        unsigned char g = pal[i * 3 + 1] << 2;
        unsigned char b = pal[i * 3 + 2] << 2;
        g_pal_lut[i] = (0xFFu << 24) | (b << 16) | (g << 8) | r;
    }
    g_pal_lut_source = pal;
    g_pal_lut_hash = pal[0] | (pal[3] << 8) | (pal[384] << 16) | (pal[765] << 24);
}

/* ---- Screen shake ---- */

static int g_shake_remaining = 0;

void Shake_Screen(int shakes) {
    g_shake_remaining = shakes;
}

/* ---- Present ---- */

void TD_SDL_Present(void) {
    if (!g_texture || !g_renderer) return;

    unsigned char* pixels = (unsigned char*)VisiblePage.Get_Buffer();
    if (!pixels) pixels = (unsigned char*)HiddenPage.Get_Buffer();
    if (!pixels) return;


    int w     = VisiblePage.Get_Width();
    int h     = VisiblePage.Get_Height();
    int pitch = VisiblePage.Get_Full_Pitch();

    Present_Ensure_Buffer(w, h);
    unsigned char* pal = (unsigned char*)Get_Palette();
    if (!pal) pal = (unsigned char*)GamePalette.Get_Data();
    if (!pal) return;

    /* Rebuild LUT only when palette changes */
    uint32_t pal_hash = pal[0] | (pal[3] << 8) | (pal[384] << 16) | (pal[765] << 24);
    if (pal != g_pal_lut_source || pal_hash != g_pal_lut_hash) {
        rebuild_pal_lut(pal);
    }

    for (int y = 0; y < h; y++) {
        const unsigned char* row = pixels + y * pitch;
        uint32_t* dst = g_rgba_buffer + y * w;
        for (int x = 0; x < w; x++) {
            dst[x] = g_pal_lut[row[x]];
        }
    }

#ifndef __ANDROID__
    extern void TD_SDL_Draw_Mouse_RGBA(uint32_t* rgba, int w, int h,
                                       const unsigned char* pal);
    TD_SDL_Draw_Mouse_RGBA(g_rgba_buffer, w, h, pal);
#endif

    SDL_UpdateTexture(g_texture, nullptr, g_rgba_buffer, w * 4);
    SDL_RenderClear(g_renderer);

    if (g_shake_remaining > 0) {
        int ox = (rand() % 5) - 2;
        int oy = (rand() % 5) - 2;
        SDL_FRect dst = { (float)ox, (float)oy, (float)w, (float)h };
        SDL_RenderTexture(g_renderer, g_texture, nullptr, &dst);
        g_shake_remaining--;
    } else {
        SDL_RenderTexture(g_renderer, g_texture, nullptr, nullptr);
    }

    SDL_RenderPresent(g_renderer);
}
