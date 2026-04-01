/*
 * sdl3_entry.cpp — SDL3 bootstrap: init, shutdown, main().
 *
 * Creates the SDL window/renderer/texture, initializes engine page
 * buffers, and dispatches to Main_Game or tool modes.
 *
 * Presentation logic  → sdl3_present.cpp
 * Input/event pump    → sdl3_input.cpp
 * Data path discovery → sdl3_data.cpp
 * Viewport sizing     → sdl3_viewport.cpp
 * Touch gestures      → sdl3_touch.cpp
 */

#include <SDL3/SDL.h>
#ifndef _WIN32
#include <SDL3/SDL_main.h>
#endif
#include "function.h"
#include "sdl3_viewport.h"
#include "sdl3_present.h"
#include "sdl3_input.h"
#include "sdl3_data.h"
#include "dbg.h"

#ifdef __ANDROID__
#include <android/log.h>
#define ANDROID_LOG_TAG "redops_rts"
#define ALOG(...) __android_log_print(ANDROID_LOG_INFO, ANDROID_LOG_TAG, __VA_ARGS__)
#endif

/* ---- SDL state (shared with present/input via extern) ---- */

SDL_Window*   g_window   = nullptr;
SDL_Renderer* g_renderer = nullptr;
SDL_Texture*  g_texture  = nullptr;

/* ---- init / shutdown ---- */

static bool TD_SDL_Init(ViewportMode mode, bool windowed) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    ViewportSize vp = Viewport_Compute(mode, nullptr);
    int buf_w = vp.w, buf_h = vp.h;

#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");

    g_window = SDL_CreateWindow("Red Alert",
                                buf_w, buf_h, SDL_WINDOW_FULLSCREEN);

    /* Re-compute now that safe area is queryable */
    if (g_window && mode == VP_DYNAMIC) {
        vp = Viewport_Compute(mode, g_window);
        buf_w = vp.w; buf_h = vp.h;
    }
#else
    if (mode == VP_MULTI && !windowed) {
        /* Span all displays with a borderless window */
        SDL_Rect desktop;
        if (Viewport_Get_Desktop_Bounds(&desktop)) {
            g_window = SDL_CreateWindow("Red Alert",
                                        desktop.w, desktop.h,
                                        SDL_WINDOW_BORDERLESS);
            if (g_window) {
                SDL_SetWindowPosition(g_window, desktop.x, desktop.y);
            }
        }
    } else if (windowed) {
        g_window = SDL_CreateWindow("Red Alert",
                                    buf_w * 2, buf_h * 2, SDL_WINDOW_RESIZABLE);
    } else {
        /* Default: exclusive fullscreen on current display */
        g_window = SDL_CreateWindow("Red Alert",
                                    buf_w, buf_h, SDL_WINDOW_FULLSCREEN);
    }
#endif
    if (!g_window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    g_renderer = SDL_CreateRenderer(g_window, nullptr);
    if (!g_renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetRenderLogicalPresentation(g_renderer, buf_w, buf_h,
                                      SDL_LOGICAL_PRESENTATION_LETTERBOX);

    g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                  SDL_TEXTUREACCESS_STREAMING, buf_w, buf_h);
    if (!g_texture) {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        return false;
    }

    Present_Ensure_Buffer(buf_w, buf_h);

    VisiblePage.Init(buf_w, buf_h, calloc(1, buf_w * buf_h), buf_w * buf_h, buf_w);
    HiddenPage.Init(buf_w, buf_h, calloc(1, buf_w * buf_h), buf_w * buf_h, buf_w);
    SysMemPage.Init(320, 200, calloc(1, 320 * 200), 320 * 200, 320);

    new (&SeenBuff) GraphicViewPortClass(&VisiblePage, 0, 0, buf_w, buf_h);
    new (&HidPage)  GraphicViewPortClass(&HiddenPage, 0, 0, buf_w, buf_h);

    ScreenWidth  = buf_w;
    ScreenHeight = buf_h;
    GameInFocus  = true;
    MouseInstalled = true;

#ifdef __ANDROID__
    ALOG("TD_SDL_Init: %dx%d (mode=%s)", buf_w, buf_h, Viewport_Mode_Name(mode));
#else
    fprintf(stderr, "TD_SDL_Init: %dx%d (mode=%s, %s)\n", buf_w, buf_h,
            Viewport_Mode_Name(mode), windowed ? "windowed" : "fullscreen");
#endif
    return true;
}

static void TD_SDL_Shutdown(void) {
    Present_Shutdown();
    if (g_texture)  { SDL_DestroyTexture(g_texture);   g_texture  = nullptr; }
    if (g_renderer) { SDL_DestroyRenderer(g_renderer); g_renderer = nullptr; }
    if (g_window)   { SDL_DestroyWindow(g_window);     g_window   = nullptr; }
    SDL_Quit();
}

/* ---- resolution switching (gameplay ↔ menus) ---- */

void TD_SDL_Switch_Resolution(int new_w, int new_h) {
    if (new_w == ScreenWidth && new_h == ScreenHeight) return;
    DBG_GFX("TD_SDL_Switch_Resolution: %dx%d -> %dx%d",
            ScreenWidth, ScreenHeight, new_w, new_h);

    free(VisiblePage.Get_Buffer());
    free(HiddenPage.Get_Buffer());
    free(SysMemPage.Get_Buffer());

    VisiblePage.Init(new_w, new_h, calloc(1, new_w * new_h), new_w * new_h, new_w);
    HiddenPage.Init(new_w, new_h, calloc(1, new_w * new_h), new_w * new_h, new_w);
    SysMemPage.Init(new_w, new_h, calloc(1, new_w * new_h), new_w * new_h, new_w);

    new (&SeenBuff) GraphicViewPortClass(&VisiblePage, 0, 0, new_w, new_h);
    new (&HidPage)  GraphicViewPortClass(&HiddenPage, 0, 0, new_w, new_h);

    ScreenWidth  = new_w;
    ScreenHeight = new_h;

    Present_Ensure_Buffer(new_w, new_h);

    if (g_texture) SDL_DestroyTexture(g_texture);
    g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                  SDL_TEXTUREACCESS_STREAMING, new_w, new_h);
    SDL_SetRenderLogicalPresentation(g_renderer, new_w, new_h,
                                      SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

/* ---- VQA helpers ---- */

void* Get_VQA_VisiblePage_Buffer(void) { return VisiblePage.Get_Buffer(); }
int   Get_VQA_VisiblePage_Width(void)  { return VisiblePage.Get_Width(); }
int   Get_VQA_VisiblePage_Height(void) { return VisiblePage.Get_Height(); }

/* ---- main ---- */

extern void VQA_Init_SDL3_Renderer(void);
extern void SDL3_Audio_Init(void);
extern void SDL3_Audio_Shutdown(void);
class AudioRendererInterface;
extern AudioRendererInterface* SDL3_Get_Audio_Renderer(void);
extern void VQA_Set_Audio_Renderer(AudioRendererInterface*);
extern void Audio_Set_Renderer(AudioRendererInterface*);

int main(int argc, char* argv[]) {

#ifdef __ANDROID__
    ALOG("Red Alert starting on Android");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");

    /* Parse --data <path> passed by the launcher (Uplink delivery path).
    ** This is filesDir/gamedata/ra/ — scanner adds its subdirs as data sources. */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
            ALOG("--data: %s", argv[i + 1]);
            TD_Data_Set_Android_Path(argv[i + 1]);
            i++;
            break;
        }
    }

    if (!TD_SDL_Init(VP_DYNAMIC, false)) {
        ALOG("TD_SDL_Init failed");
        return 1;
    }

    VQA_Init_SDL3_Renderer();
    SDL3_Audio_Init();
    Audio_Set_Renderer(SDL3_Get_Audio_Renderer());
    VQA_Set_Audio_Renderer(SDL3_Get_Audio_Renderer());
    if (SDL3_Get_Audio_Renderer()) SoundType = SFX_TEMP;
    /* startup.cpp only sets SoundOn inside cfile.Is_Available(), so if
     * REDALERT.INI is absent the engine defaults to silent. Force it on. */
    extern BOOL SoundOn;
    SoundOn = (SDL3_Get_Audio_Renderer() != nullptr) ? TRUE : FALSE;
    Platform_Set_PumpEvents(TD_SDL_PumpEvents);

    TD_Setup_Data_Paths();

    Err_Log_Init(TD_Get_Log_Path());
    Err_Crash_Handler_Init();

    ALOG("Entering Main_Game");
    Main_Game(argc, argv);
    SDL3_Audio_Shutdown();
    Err_Log_Shutdown();
    TD_SDL_Shutdown();
    return 0;

#else
    /* ---- Desktop ---- */

    TD_Data_Load_Config();

    /* Pre-parse --help and --use before SDL init */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            TD_Print_Help(argv[0]);
            return 0;
        }
        if (strcmp(argv[i], "--use") == 0 && i + 1 < argc) {
            TD_Data_Set_Use_Index(atoi(argv[++i]));
        }
    }

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--list") == 0) {
            return TD_Data_List_Sources();
        }
    }

    /* Parse viewport, window, and debug flags */
    ViewportMode vp_mode = VP_DYNAMIC;
    bool windowed = false;
    extern bool Debug_Flag;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--legacy")   == 0) { vp_mode = VP_LEGACY; TD_Data_Set_Legacy_Mode(true); }
        if (strcmp(argv[i], "--high")     == 0) vp_mode = VP_HIGH;
        if (strcmp(argv[i], "--multi")    == 0) vp_mode = VP_MULTI;
        if (strcmp(argv[i], "--windowed") == 0) windowed = true;
        if (strcmp(argv[i], "--debug")    == 0) Debug_Flag = true;
    }
    if (!TD_SDL_Init(vp_mode, windowed)) return 1;

    VQA_Init_SDL3_Renderer();
    SDL3_Audio_Init();
    Audio_Set_Renderer(SDL3_Get_Audio_Renderer());
    VQA_Set_Audio_Renderer(SDL3_Get_Audio_Renderer());
    if (SDL3_Get_Audio_Renderer()) SoundType = SFX_TEMP;
    Platform_Set_PumpEvents(TD_SDL_PumpEvents);

    /* Ensure sound is enabled even without REDALERT.INI present.
     * startup.cpp only sets SoundOn inside cfile.Is_Available(), so
     * if the config file doesn't exist the engine defaults to silent. */
    extern BOOL SoundOn;
    SoundOn = (SDL3_Get_Audio_Renderer() != nullptr) ? TRUE : FALSE;

    TD_Setup_Data_Paths();

    Err_Crash_Handler_Init();

    Main_Game(argc, argv);
    SDL3_Audio_Shutdown();
    TD_SDL_Shutdown();
    return 0;
#endif
}
