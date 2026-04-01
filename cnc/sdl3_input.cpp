/*
 * sdl3_input.cpp — SDL event pump, keyboard/mouse translation.
 *
 * Translates SDL3 events into the engine's KN_* key codes and updates
 * mouse position.  Called from Check_Key_Num() whenever the engine
 * polls for input.
 */

#include <SDL3/SDL.h>
#include "function.h"
#include "sdl3_input.h"
#include "sdl3_present.h"

#ifdef __ANDROID__
#include "sdl3_touch.h"
#endif

/* SDL objects owned by sdl3_entry.cpp */
extern SDL_Window*   g_window;
extern SDL_Renderer* g_renderer;

/* ---- shared state ---- */

int   g_mouse_x = 0, g_mouse_y = 0;
static int g_raw_mouse_x = 0, g_raw_mouse_y = 0;
int   MouseQX = 0, MouseQY = 0;
bool  g_vqa_playing = false;
float g_scroll_zoom_delta = 0.0f;

/* ---- helpers ---- */

/*
 * Convert an ASCII character to an IBM PC scancode (KN_*) with shift bit.
 * Used to feed SDL_EVENT_TEXT_INPUT characters into the engine's key buffer.
 */
static int ascii_to_kn(char ch) {
    static const char unshifted[] = "1234567890-=\0\0qwertyuiop[]\0\0asdfghjkl;'`\0\\zxcvbnm,./";
    static const char shifted[]   = "!@#$%^&*()_+\0\0QWERTYUIOP{}\0\0ASDFGHJKL:\"~\0|ZXCVBNM<>?";

    if (ch == ' ')  return KN_SPACE;
    if (ch == '\r' || ch == '\n') return KN_RETURN;
    if (ch == '\b') return KN_BACKSPACE;

    for (int i = 0; unshifted[i]; i++) {
        if (unshifted[i] == ch) return i + 2;
    }
    for (int i = 0; shifted[i]; i++) {
        if (shifted[i] == ch) return (i + 2) | KN_SHIFT_BIT;
    }
    if (ch >= 'a' && ch <= 'z') {
        for (int i = 0; shifted[i]; i++) {
            if (shifted[i] == (ch - 32)) return i + 2;
        }
    }
    return 0;
}

/* ---- keyboard show/hide ---- */

void Platform_Show_Keyboard(bool show) {
#ifdef __ANDROID__
    if (!g_window) return;
    if (show) {
        SDL_StartTextInput(g_window);
    } else {
        SDL_StopTextInput(g_window);
    }
#else
    (void)show;
#endif
}

/* ---- event pump ---- */

void TD_SDL_PumpEvents(void) {
#ifdef DEBUG
    static int pump_count = 0;
    if (pump_count++ < 3) { fprintf(stderr, "PUMP %d\n", pump_count); fflush(stderr); }
#endif
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_QUIT:
                GameActive = false;
#ifdef USE_RENDER_BRIDGE
                // Render bridge has its own main loop that checks GameActive.
                // Return instead of exit() so GL, audio, and SDL tear down cleanly.
                return;
#else
                exit(0);
#endif

            case SDL_EVENT_KEY_DOWN:
                if (event.key.repeat) break;  /* ignore held-key repeats */
                /* Alt+Enter toggles fullscreen */
                if (event.key.scancode == SDL_SCANCODE_RETURN &&
                    (event.key.mod & SDL_KMOD_ALT)) {
                    if (g_window) {
                        Uint32 flags = SDL_GetWindowFlags(g_window);
                        SDL_SetWindowFullscreen(g_window,
                            (flags & SDL_WINDOW_FULLSCREEN) ? false : true);
                    }
                    break;
                }
                {
                    int kn = 0;
                    switch (event.key.scancode) {
                        case SDL_SCANCODE_ESCAPE:    kn = KN_ESC; break;
                        case SDL_SCANCODE_AC_BACK:   kn = KN_ESC; break;
                        case SDL_SCANCODE_RETURN:    kn = KN_RETURN; break;
                        case SDL_SCANCODE_SPACE:     kn = KN_SPACE; break;
                        case SDL_SCANCODE_BACKSPACE: kn = KN_BACKSPACE; break;
                        case SDL_SCANCODE_TAB:       kn = KN_TAB; break;
                        case SDL_SCANCODE_DELETE:    kn = KN_DELETE; break;
                        case SDL_SCANCODE_INSERT:    kn = KN_INSERT; break;
                        case SDL_SCANCODE_HOME:      kn = KN_HOME; break;
                        case SDL_SCANCODE_END:       kn = KN_END; break;
                        case SDL_SCANCODE_PAGEUP:    kn = KN_PGUP; break;
                        case SDL_SCANCODE_PAGEDOWN:  kn = KN_PGDN; break;
                        case SDL_SCANCODE_UP:        kn = KN_UP; break;
                        case SDL_SCANCODE_DOWN:      kn = KN_DOWN; break;
                        case SDL_SCANCODE_LEFT:      kn = KN_LEFT; break;
                        case SDL_SCANCODE_RIGHT:     kn = KN_RIGHT; break;
                        case SDL_SCANCODE_GRAVE:     kn = KN_GRAVE; break;
                        case SDL_SCANCODE_A: kn = KN_A; break;
                        case SDL_SCANCODE_B: kn = KN_B; break;
                        case SDL_SCANCODE_C: kn = KN_C; break;
                        case SDL_SCANCODE_D: kn = KN_D; break;
                        case SDL_SCANCODE_E: kn = KN_E; break;
                        case SDL_SCANCODE_F: kn = KN_F; break;
                        case SDL_SCANCODE_G: kn = KN_G; break;
                        case SDL_SCANCODE_H: kn = KN_H; break;
                        case SDL_SCANCODE_I: kn = KN_I; break;
                        case SDL_SCANCODE_J: kn = KN_J; break;
                        case SDL_SCANCODE_K: kn = KN_K; break;
                        case SDL_SCANCODE_L: kn = KN_L; break;
                        case SDL_SCANCODE_M: kn = KN_M; break;
                        case SDL_SCANCODE_N: kn = KN_N; break;
                        case SDL_SCANCODE_O: kn = KN_O; break;
                        case SDL_SCANCODE_P: kn = KN_P; break;
                        case SDL_SCANCODE_Q: kn = KN_Q; break;
                        case SDL_SCANCODE_R: kn = KN_R; break;
                        case SDL_SCANCODE_S: kn = KN_S; break;
                        case SDL_SCANCODE_T: kn = KN_T; break;
                        case SDL_SCANCODE_U: kn = KN_U; break;
                        case SDL_SCANCODE_V: kn = KN_V; break;
                        case SDL_SCANCODE_W: kn = KN_W; break;
                        case SDL_SCANCODE_X: kn = KN_X; break;
                        case SDL_SCANCODE_Y: kn = KN_Y; break;
                        case SDL_SCANCODE_Z: kn = KN_Z; break;
                        case SDL_SCANCODE_1: kn = KN_1; break;
                        case SDL_SCANCODE_2: kn = KN_2; break;
                        case SDL_SCANCODE_3: kn = KN_3; break;
                        case SDL_SCANCODE_4: kn = KN_4; break;
                        case SDL_SCANCODE_5: kn = KN_5; break;
                        case SDL_SCANCODE_6: kn = KN_6; break;
                        case SDL_SCANCODE_7: kn = KN_7; break;
                        case SDL_SCANCODE_8: kn = KN_8; break;
                        case SDL_SCANCODE_9: kn = KN_9; break;
                        case SDL_SCANCODE_0: kn = KN_0; break;
                        case SDL_SCANCODE_SLASH: kn = KN_SLASH; break;
                        case SDL_SCANCODE_MINUS:        kn = 12; break;
                        case SDL_SCANCODE_EQUALS:       kn = 13; break;
                        case SDL_SCANCODE_LEFTBRACKET:  kn = 26; break;
                        case SDL_SCANCODE_RIGHTBRACKET: kn = 27; break;
                        case SDL_SCANCODE_BACKSLASH:    kn = 43; break;
                        case SDL_SCANCODE_SEMICOLON:    kn = 39; break;
                        case SDL_SCANCODE_APOSTROPHE:   kn = 40; break;
                        case SDL_SCANCODE_COMMA:        kn = 51; break;
                        case SDL_SCANCODE_PERIOD:       kn = 52; break;
                        case SDL_SCANCODE_F1:  kn = KN_F1; break;
                        case SDL_SCANCODE_F2:  kn = KN_F2; break;
                        case SDL_SCANCODE_F3:  kn = KN_F3; break;
                        case SDL_SCANCODE_F4:  kn = KN_F4; break;
                        case SDL_SCANCODE_F5:  kn = KN_F5; break;
                        case SDL_SCANCODE_F6:  kn = KN_F6; break;
                        case SDL_SCANCODE_F7:  kn = KN_F7; break;
                        case SDL_SCANCODE_F8:  kn = KN_F8; break;
                        case SDL_SCANCODE_F9:  kn = KN_F9; break;
                        case SDL_SCANCODE_F10: kn = KN_F10; break;
                        case SDL_SCANCODE_F11: kn = KN_F11; break;
                        case SDL_SCANCODE_F12: kn = KN_F12; break;
                        default: break;
                    }
                    if (kn) {
                        if (event.key.mod & SDL_KMOD_SHIFT) kn |= KN_SHIFT_BIT;
                        if (event.key.mod & SDL_KMOD_CTRL)  kn |= KN_CTRL_BIT;
                        if (event.key.mod & SDL_KMOD_ALT)   kn |= KN_ALT_BIT;
                        Stuff_Key_Num(kn);
                    }
                }
                break;

            case SDL_EVENT_KEY_UP:
                break;

            case SDL_EVENT_TEXT_INPUT:
                /* Handled by KEY_DOWN — don't double-process */
                break;

            case SDL_EVENT_MOUSE_MOTION: {
                float rx, ry;
                if (g_renderer) {
                    SDL_RenderCoordinatesFromWindow(g_renderer, event.motion.x, event.motion.y, &rx, &ry);
                } else {
                    /* No SDL_Renderer (GL bridge build) — manual coordinate mapping.
                    ** Map display pixels to game buffer pixels using letterbox scaling.
                    ** SDL_GetWindowSizeInPixels returns game buffer size for fullscreen,
                    ** so use display resolution instead. */
                    int win_w = 0, win_h = 0;
                    SDL_DisplayID disp = SDL_GetDisplayForWindow(g_window);
                    if (!disp) disp = SDL_GetPrimaryDisplay();
                    const SDL_DisplayMode* dm = SDL_GetDesktopDisplayMode(disp);
                    if (dm && dm->w > 0 && dm->h > 0) {
                        win_w = dm->w;
                        win_h = dm->h;
                    } else {
                        SDL_GetWindowSizeInPixels(g_window, &win_w, &win_h);
                    }
#ifdef USE_RENDER_BRIDGE
                    /* Gameplay uses bridge-owned logical screen size. Menus still
                    ** use the legacy ScreenWidth/ScreenHeight buffer space. */
                    int log_w = 0, log_h = 0;
                    extern bool InMainLoop;
                    if (InMainLoop) {
                        extern void Render_Bridge_Get_Logical_Screen_Size(int& w, int& h);
                        Render_Bridge_Get_Logical_Screen_Size(log_w, log_h);
                    }
                    if (log_w <= 0 || log_h <= 0) {
                        log_w = ScreenWidth;
                        log_h = ScreenHeight;
                    }
#else
                    int log_w = ScreenWidth;
                    int log_h = ScreenHeight;
#endif
                    float scale_x = (win_w > 0) ? static_cast<float>(win_w) / log_w : 1.0f;
                    float scale_y = (win_h > 0) ? static_cast<float>(win_h) / log_h : 1.0f;
                    float scale = (scale_x < scale_y) ? scale_x : scale_y;
                    float off_x = (win_w - log_w * scale) * 0.5f;
                    float off_y = (win_h - log_h * scale) * 0.5f;
                    rx = (event.motion.x - off_x) / scale;
                    ry = (event.motion.y - off_y) / scale;
                }
                g_raw_mouse_x = (int)rx;
                g_raw_mouse_y = (int)ry;
#ifdef USE_RENDER_BRIDGE
                {
                    int clamp_w = 0;
                    int clamp_h = 0;
                    extern bool InMainLoop;
                    if (InMainLoop) {
                        extern void Render_Bridge_Get_Logical_Screen_Size(int& w, int& h);
                        Render_Bridge_Get_Logical_Screen_Size(clamp_w, clamp_h);
                    }
                    if (clamp_w <= 0 || clamp_h <= 0) {
                        clamp_w = ScreenWidth;
                        clamp_h = ScreenHeight;
                    }
                    if (g_raw_mouse_x < 0) g_raw_mouse_x = 0;
                    if (g_raw_mouse_y < 0) g_raw_mouse_y = 0;
                    if (g_raw_mouse_x >= clamp_w) g_raw_mouse_x = clamp_w - 1;
                    if (g_raw_mouse_y >= clamp_h) g_raw_mouse_y = clamp_h - 1;
                }
#else
                if (g_raw_mouse_x < 0) g_raw_mouse_x = 0;
                if (g_raw_mouse_y < 0) g_raw_mouse_y = 0;
                if (g_raw_mouse_x >= ScreenWidth) g_raw_mouse_x = ScreenWidth - 1;
                if (g_raw_mouse_y >= ScreenHeight) g_raw_mouse_y = ScreenHeight - 1;
#endif
                g_mouse_x = g_raw_mouse_x;
                g_mouse_y = g_raw_mouse_y;
                MouseQX = g_mouse_x;
                MouseQY = g_mouse_y;
                if (_Kbd) {
                    _Kbd->MouseQX = g_mouse_x;
                    _Kbd->MouseQY = g_mouse_y;
                }
                break;
            }

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (event.button.button == SDL_BUTTON_LEFT)
                    Stuff_Key_Num(KN_LMOUSE);
                else if (event.button.button == SDL_BUTTON_RIGHT)
                    Stuff_Key_Num(KN_RMOUSE);
                else if (event.button.button == SDL_BUTTON_MIDDLE)
                    Stuff_Key_Num(KN_MMOUSE);
                break;

            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (event.button.button == SDL_BUTTON_LEFT)
                    Stuff_Key_Num(KN_LMOUSE | KN_RLSE_BIT);
                else if (event.button.button == SDL_BUTTON_RIGHT)
                    Stuff_Key_Num(KN_RMOUSE | KN_RLSE_BIT);
                else if (event.button.button == SDL_BUTTON_MIDDLE)
                    Stuff_Key_Num(KN_MMOUSE | KN_RLSE_BIT);
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                g_scroll_zoom_delta += event.wheel.y;
                break;

#ifdef __ANDROID__
            case SDL_EVENT_FINGER_DOWN:
                Touch_Handle_Finger_Down(event);
                break;
            case SDL_EVENT_FINGER_MOTION:
                Touch_Handle_Finger_Motion(event);
                break;
            case SDL_EVENT_FINGER_UP:
                Touch_Handle_Finger_Up(event);
                break;

            case SDL_EVENT_WILL_ENTER_BACKGROUND:
                GameInFocus = false;
                break;

            case SDL_EVENT_DID_ENTER_FOREGROUND:
                GameInFocus = true;
                break;
#endif

            default:
                break;
        }
    }

#ifdef __ANDROID__
    Touch_Tick();
#endif

    /* Tick limiting — present at 25fps max, yield CPU otherwise */
    if (!g_vqa_playing) {
        static Uint64 last_tick = 0;
        Uint64 now = SDL_GetTicks();
        Uint64 elapsed = now - last_tick;
        if (elapsed >= 40) {
            TD_SDL_Present();
            last_tick = now;
        } else {
            SDL_Delay(1);
        }
    }

#ifdef USE_RENDER_BRIDGE
    /* Transform mouse coordinates for zoom AFTER present (which applies zoom).
    ** Updates g_mouse_x/y and _Kbd->MouseQX/Y so the game sees correct positions. */
    {
        extern void Render_Bridge_Transform_Mouse();
        Render_Bridge_Transform_Mouse();
        MouseQX = g_mouse_x;
        MouseQY = g_mouse_y;
        if (_Kbd) {
            _Kbd->MouseQX = g_mouse_x;
            _Kbd->MouseQY = g_mouse_y;
        }
    }
#endif
}

/* ---- mouse getters ---- */

static Uint64 g_last_pump_ms = 0;
static void pump_if_needed(void) {
    Uint64 now = SDL_GetTicks();
    if (now != g_last_pump_ms) {
        g_last_pump_ms = now;
        TD_SDL_PumpEvents();
    }
}

int Get_Mouse_X(void) { pump_if_needed(); return g_mouse_x; }
int Get_Mouse_Y(void) { pump_if_needed(); return g_mouse_y; }
void TD_SDL_Get_Raw_Mouse_Position(int& x, int& y) { x = g_raw_mouse_x; y = g_raw_mouse_y; }
