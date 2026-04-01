/*
 * sdl3_input.cpp — SDL event pump, keyboard/mouse translation (Red Alert).
 *
 * Translates SDL3 events into Win32 VK-based KN_* key codes used by
 * RA's WWKeyboardClass. Feeds keys via _Kbd->Put().
 */

#include <SDL3/SDL.h>
#include "function.h"
#include "key.h"
#include "sdl3_input.h"
#include "sdl3_present.h"

extern WWKeyboardClass* _Kbd;
extern KeyboardClass* Keyboard;

/* Global mouse position used by non-WIN32 KeyboardClass (jshell.h) */
extern int MouseQX;
extern int MouseQY;

/* Legacy key buffer used by non-WIN32 KeyboardClass (Check_Key_Num/Get_Key_Num) */
extern void Stuff_Key_Num(int key);

#ifdef __ANDROID__
#include "sdl3_touch.h"
#endif

/* SDL objects owned by sdl3_entry.cpp */
extern SDL_Window*   g_window;
extern SDL_Renderer* g_renderer;

/* ---- shared state ---- */

int  g_mouse_x = 0, g_mouse_y = 0;
bool g_vqa_playing = false;

/* ---- SDL scancode to VK code mapping ---- */

static unsigned short sdl_to_vk(SDL_Scancode sc) {
    switch (sc) {
        case SDL_SCANCODE_ESCAPE:    return VK_ESCAPE;
        case SDL_SCANCODE_AC_BACK:   return VK_ESCAPE;
        case SDL_SCANCODE_RETURN:    return VK_RETURN;
        case SDL_SCANCODE_SPACE:     return VK_SPACE;
        case SDL_SCANCODE_BACKSPACE: return VK_BACK;
        case SDL_SCANCODE_TAB:       return VK_TAB;
        case SDL_SCANCODE_DELETE:    return VK_DELETE;
        case SDL_SCANCODE_INSERT:    return VK_INSERT;
        case SDL_SCANCODE_HOME:      return VK_HOME;
        case SDL_SCANCODE_END:       return VK_END;
        case SDL_SCANCODE_PAGEUP:    return VK_PRIOR;
        case SDL_SCANCODE_PAGEDOWN:  return VK_NEXT;
        case SDL_SCANCODE_UP:        return VK_UP;
        case SDL_SCANCODE_DOWN:      return VK_DOWN;
        case SDL_SCANCODE_LEFT:      return VK_LEFT;
        case SDL_SCANCODE_RIGHT:     return VK_RIGHT;

        case SDL_SCANCODE_A: return VK_A;
        case SDL_SCANCODE_B: return VK_B;
        case SDL_SCANCODE_C: return VK_C;
        case SDL_SCANCODE_D: return VK_D;
        case SDL_SCANCODE_E: return VK_E;
        case SDL_SCANCODE_F: return VK_F;
        case SDL_SCANCODE_G: return VK_G;
        case SDL_SCANCODE_H: return VK_H;
        case SDL_SCANCODE_I: return VK_I;
        case SDL_SCANCODE_J: return VK_J;
        case SDL_SCANCODE_K: return VK_K;
        case SDL_SCANCODE_L: return VK_L;
        case SDL_SCANCODE_M: return VK_M;
        case SDL_SCANCODE_N: return VK_N;
        case SDL_SCANCODE_O: return VK_O;
        case SDL_SCANCODE_P: return VK_P;
        case SDL_SCANCODE_Q: return VK_Q;
        case SDL_SCANCODE_R: return VK_R;
        case SDL_SCANCODE_S: return VK_S;
        case SDL_SCANCODE_T: return VK_T;
        case SDL_SCANCODE_U: return VK_U;
        case SDL_SCANCODE_V: return VK_V;
        case SDL_SCANCODE_W: return VK_W;
        case SDL_SCANCODE_X: return VK_X;
        case SDL_SCANCODE_Y: return VK_Y;
        case SDL_SCANCODE_Z: return VK_Z;

        case SDL_SCANCODE_0: return VK_0;
        case SDL_SCANCODE_1: return VK_1;
        case SDL_SCANCODE_2: return VK_2;
        case SDL_SCANCODE_3: return VK_3;
        case SDL_SCANCODE_4: return VK_4;
        case SDL_SCANCODE_5: return VK_5;
        case SDL_SCANCODE_6: return VK_6;
        case SDL_SCANCODE_7: return VK_7;
        case SDL_SCANCODE_8: return VK_8;
        case SDL_SCANCODE_9: return VK_9;

        case SDL_SCANCODE_F1:  return VK_F1;
        case SDL_SCANCODE_F2:  return VK_F2;
        case SDL_SCANCODE_F3:  return VK_F3;
        case SDL_SCANCODE_F4:  return VK_F4;
        case SDL_SCANCODE_F5:  return VK_F5;
        case SDL_SCANCODE_F6:  return VK_F6;
        case SDL_SCANCODE_F7:  return VK_F7;
        case SDL_SCANCODE_F8:  return VK_F8;
        case SDL_SCANCODE_F9:  return VK_F9;
        case SDL_SCANCODE_F10: return VK_F10;
        case SDL_SCANCODE_F11: return VK_F11;
        case SDL_SCANCODE_F12: return VK_F12;

        case SDL_SCANCODE_GRAVE:        return VK_NONE_C0;
        case SDL_SCANCODE_MINUS:        return VK_NONE_BD;
        case SDL_SCANCODE_EQUALS:       return VK_NONE_BB;
        case SDL_SCANCODE_LEFTBRACKET:  return VK_NONE_DB;
        case SDL_SCANCODE_RIGHTBRACKET: return VK_NONE_DD;
        case SDL_SCANCODE_BACKSLASH:    return VK_NONE_DC;
        case SDL_SCANCODE_SEMICOLON:    return VK_NONE_BA;
        case SDL_SCANCODE_APOSTROPHE:   return VK_NONE_DE;
        case SDL_SCANCODE_COMMA:        return VK_NONE_BC;
        case SDL_SCANCODE_PERIOD:       return VK_NONE_BE;
        case SDL_SCANCODE_SLASH:        return VK_NONE_BF;

        default: return 0;
    }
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
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_QUIT:
                GameActive = false;
                exit(0);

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
                    unsigned short vk = sdl_to_vk(event.key.scancode);
                    if (vk) {
                        if (event.key.mod & SDL_KMOD_SHIFT) vk |= KN_SHIFT_BIT;
                        if (event.key.mod & SDL_KMOD_CTRL)  vk |= KN_CTRL_BIT;
                        if (event.key.mod & SDL_KMOD_ALT)   vk |= KN_ALT_BIT;
                        if (_Kbd) _Kbd->Put(vk);
                    }
                }
                break;

            case SDL_EVENT_KEY_UP:
                {
                    unsigned short vk = sdl_to_vk(event.key.scancode);
                    if (vk) {
                        vk |= KN_RLSE_BIT;
                        if (_Kbd) _Kbd->Put(vk);
                    }
                }
                break;

            case SDL_EVENT_TEXT_INPUT:
                /* Convert text input to VK key events for soft keyboard support.
                 * Android soft keyboards often send TEXT_INPUT without KEY_DOWN. */
                for (const char* p = event.text.text; *p; p++) {
                    unsigned short vk = 0;
                    char ch = *p;
                    if (ch >= 'a' && ch <= 'z') {
                        vk = (unsigned short)('A' + (ch - 'a'));
                    } else if (ch >= 'A' && ch <= 'Z') {
                        vk = (unsigned short)ch | KN_SHIFT_BIT;
                    } else if (ch >= '0' && ch <= '9') {
                        vk = (unsigned short)ch;
                    } else if (ch == ' ') {
                        vk = VK_SPACE;
                    } else if (ch == '\r' || ch == '\n') {
                        vk = VK_RETURN;
                    } else if (ch == '\b') {
                        vk = VK_BACK;
                    }
                    if (vk && _Kbd) {
                        _Kbd->Put(vk);
                        _Kbd->Put((vk & 0xFF) | KN_RLSE_BIT);
                    }
                }
                break;

            case SDL_EVENT_MOUSE_MOTION: {
                float rx, ry;
                SDL_RenderCoordinatesFromWindow(g_renderer, event.motion.x, event.motion.y, &rx, &ry);
                g_mouse_x = (int)rx;
                g_mouse_y = (int)ry;
                if (g_mouse_x < 0) g_mouse_x = 0;
                if (g_mouse_y < 0) g_mouse_y = 0;
                if (g_mouse_x >= ScreenWidth) g_mouse_x = ScreenWidth - 1;
                if (g_mouse_y >= ScreenHeight) g_mouse_y = ScreenHeight - 1;
                /* Update both WWKeyboardClass and global mouse vars
                ** (non-WIN32 KeyboardClass reads from the globals) */
                if (_Kbd) {
                    _Kbd->MouseQX = g_mouse_x;
                    _Kbd->MouseQY = g_mouse_y;
                }
                MouseQX = g_mouse_x;
                MouseQY = g_mouse_y;
                break;
            }

            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                unsigned short vk = 0;
                if (event.button.button == SDL_BUTTON_LEFT)       vk = KN_LMOUSE;
                else if (event.button.button == SDL_BUTTON_RIGHT)  vk = KN_RMOUSE;
                else if (event.button.button == SDL_BUTTON_MIDDLE) vk = KN_MMOUSE;
                if (vk) {
                    if (_Kbd) _Kbd->Put(vk);
                    Stuff_Key_Num(vk);
                }
                break;
            }

            case SDL_EVENT_MOUSE_BUTTON_UP: {
                unsigned short vk = 0;
                if (event.button.button == SDL_BUTTON_LEFT)       vk = KN_LMOUSE;
                else if (event.button.button == SDL_BUTTON_RIGHT)  vk = KN_RMOUSE;
                else if (event.button.button == SDL_BUTTON_MIDDLE) vk = KN_MMOUSE;
                if (vk) {
                    vk |= KN_RLSE_BIT;
                    if (_Kbd) _Kbd->Put(vk);
                    Stuff_Key_Num(vk);
                }
                break;
            }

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
