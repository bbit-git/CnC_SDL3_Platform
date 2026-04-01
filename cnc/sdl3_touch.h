/*
 * sdl3_touch.h — Android touch gesture state machine.
 *
 * Translates raw SDL3 finger events into game actions:
 *   - Quick swipe  → grab-and-drag map scroll
 *   - Quick tap     → left click  (select unit / interact)
 *   - Long press    → right click (issue order)
 *   - Hold + drag   → rubber-band group selection
 */
#ifndef SDL3_TOUCH_H
#define SDL3_TOUCH_H

#ifdef __ANDROID__

#include <SDL3/SDL.h>

/* Virtual mouse-button state for touch gestures.
 * Key_Down(KN_LMOUSE) checks this so the engine sees "held" during
 * rubber-band selection (SDL_GetMouseState never reports a physical press). */
extern bool g_touch_lmouse_held;

/* Call from TD_SDL_PumpEvents for each FINGER event */
void Touch_Handle_Finger_Down(const SDL_Event& event);
void Touch_Handle_Finger_Motion(const SDL_Event& event);
void Touch_Handle_Finger_Up(const SDL_Event& event);

/* Call once per pump, after the event loop, for time-based transitions */
void Touch_Tick(void);

#endif /* __ANDROID__ */
#endif /* SDL3_TOUCH_H */
