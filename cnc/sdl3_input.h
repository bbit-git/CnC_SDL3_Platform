/*
 * sdl3_input.h — SDL event pump, keyboard/mouse translation.
 */
#ifndef SDL3_INPUT_H
#define SDL3_INPUT_H

void TD_SDL_PumpEvents(void);
int  Get_Mouse_X(void);
int  Get_Mouse_Y(void);
void TD_SDL_Get_Raw_Mouse_Position(int& x, int& y);
void Platform_Show_Keyboard(bool show);

/* Shared state (read by touch, stubs, entry) */
extern int  g_mouse_x, g_mouse_y;
extern bool g_vqa_playing;

#endif /* SDL3_INPUT_H */
