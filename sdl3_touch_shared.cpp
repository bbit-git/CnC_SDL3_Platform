/*
 * sdl3_touch_shared.cpp — Shared Android touch gesture state machine.
 *
 * Included by both TD and RA platform builds so touch behavior stays
 * identical across games without maintaining duplicated logic.
 *
 * Gesture table (one finger):
 *   Tap, lift quickly               -> left click
 *   Swipe >10px (tactical)          -> tactical-map drag (grab-and-scroll)
 *   Hold still >=180ms, then drag   -> tactical-map rubber-band selection
 *   Hold still >=500ms, release     -> right click (cancel production, unit commands)
 */
#ifdef __ANDROID__

#include <SDL3/SDL.h>
#include "function.h"

/* ---- externals from sdl3_entry.cpp ---- */
extern SDL_Window*   g_window;
extern SDL_Renderer* g_renderer;
extern int           g_mouse_x, g_mouse_y;
extern int           MouseQX, MouseQY;
#ifdef GAME_RA
extern WWKeyboardClass* _Kbd;
#endif

/* ---- tuning constants ---- */
#define TOUCH_DRAG_THRESHOLD  10   /* pixels before entering drag mode        */
#define TOUCH_SELECT_MS      180   /* ms of stillness -> selection mode       */
#define TOUCH_LONG_PRESS_MS  500   /* ms without drag -> right-click on lift  */

/* ---- virtual mouse-button state ---- */
bool g_touch_lmouse_held = false;

/* When false, all touches are treated as UI taps (no tactical-map drag).
 * The engine sets this to false on non-gameplay screens (score, menus). */
bool g_touch_gameplay_active = true;

/* ---- state machine ---- */
static enum {
    TOUCH_IDLE,
    TOUCH_DOWN,       /* finger down, waiting to classify gesture */
    TOUCH_DRAGGING,   /* quick swipe -> scrolling the map         */
    TOUCH_SELECTING   /* held still >=100ms -> band-box mode      */
} g_state = TOUCH_IDLE;

static int    g_down_x, g_down_y;       /* game-coord at initial touch    */
static int    g_last_x, g_last_y;       /* previous position (drag delta) */
static Uint64 g_down_time;              /* SDL_GetTicks() at FINGER_DOWN  */
static bool   g_lmouse_sent;            /* KN_LMOUSE injected yet?        */
static bool   g_down_in_tactical;       /* touch began over tactical map  */

/* ---- helpers ---- */

/* Convert normalised finger coords to clamped game-space coords */
static void finger_to_game(const SDL_Event& ev, int& gx, int& gy)
{
    int win_w = 1, win_h = 1;
    SDL_GetWindowSize(g_window, &win_w, &win_h);
    float rx, ry;
    SDL_RenderCoordinatesFromWindow(g_renderer,
        ev.tfinger.x * win_w, ev.tfinger.y * win_h, &rx, &ry);
    gx = SDL_clamp((int)rx, 0, ScreenWidth - 1);
    gy = SDL_clamp((int)ry, 0, ScreenHeight - 1);
}

static void set_cursor(int x, int y)
{
    g_mouse_x = x;
    g_mouse_y = y;
    MouseQX = x;
    MouseQY = y;
    if (_Kbd) {
        _Kbd->MouseQX = x;
        _Kbd->MouseQY = y;
    }
}

/*
 * RA consumes pointer clicks through WWKeyboardClass while TD still relies on
 * the legacy key buffer. Feed both paths so synthetic touch clicks match the
 * physical mouse-button handling used by each game.
 */
static void inject_pointer_key(int key)
{
#ifdef GAME_RA
    if (_Kbd) {
        _Kbd->Put(key);
    }
#endif
    Stuff_Key_Num(key);
}

static bool is_tactical_point(int x, int y)
{
    if (!g_touch_gameplay_active) return false;

    int tac_x2 = Map.TacPixelX + Lepton_To_Pixel(Map.TacLeptonWidth);
    int tac_y2 = Map.TacPixelY + Lepton_To_Pixel(Map.TacLeptonHeight);

    return x >= Map.TacPixelX && y >= Map.TacPixelY && x < tac_x2 && y < tac_y2;
}

static int signed_pixel_delta_to_lepton(int pixel_delta)
{
    return (pixel_delta * ICON_LEPTON_W) / ICON_PIXEL_W;
}

/* ---- event handlers ---- */

void Touch_Handle_Finger_Down(const SDL_Event& event)
{
    int gx, gy;
    finger_to_game(event, gx, gy);

    g_state = TOUCH_DOWN;
    g_down_x = gx;
    g_down_y = gy;
    g_last_x = gx;
    g_last_y = gy;
    g_down_time = SDL_GetTicks();
    g_lmouse_sent = false;
    g_down_in_tactical = is_tactical_point(gx, gy);

    set_cursor(gx, gy);
}

void Touch_Handle_Finger_Motion(const SDL_Event& event)
{
    int gx, gy;
    finger_to_game(event, gx, gy);

    /* --- classify gesture while still in TOUCH_DOWN --- */
    if (g_state == TOUCH_DOWN) {
        int dx = gx - g_down_x;
        int dy = gy - g_down_y;
        int dist_sq = dx * dx + dy * dy;
        Uint64 held_ms = SDL_GetTicks() - g_down_time;

        if (g_down_in_tactical && dist_sq > TOUCH_DRAG_THRESHOLD * TOUCH_DRAG_THRESHOLD) {
            /*
             * Tactical-map movement should stay in drag-scroll unless the user
             * has already committed to the hold-to-select gesture. A 100ms
             * window was too short on touchscreens and classified ordinary
             * drags as selection before motion crossed the drag threshold.
             */
            if (g_lmouse_sent) {
                g_state = TOUCH_SELECTING;   /* moved after hold -> band-box */
            } else {
                g_state = TOUCH_DRAGGING;    /* movement wins -> map scroll   */
            }
        } else if (g_down_in_tactical && held_ms >= TOUCH_SELECT_MS) {
            g_state = TOUCH_SELECTING;       /* timer expired, small movement */
        }
    }

    /* --- act on current state --- */
    if (g_state == TOUCH_SELECTING) {
        if (!g_lmouse_sent) {
            /* Anchor band-box at original touch-down position.
             * Don't update cursor yet - let engine read anchor this frame. */
            set_cursor(g_down_x, g_down_y);
            inject_pointer_key(KN_LMOUSE);
            g_lmouse_sent = true;
            g_touch_lmouse_held = true;
        } else {
            /* Engine's Mouse_Left_Held() draws the rubber band */
            set_cursor(gx, gy);
        }

    } else if (g_state == TOUCH_DRAGGING) {
        int dx = gx - g_last_x;
        int dy = gy - g_last_y;
        if (dx != 0 || dy != 0) {
            /*
             * Accumulate against DesiredTacticalCoord, not TacticalCoord.
             * The engine applies desired scroll during redraw, so finger
             * motion can outpace TacticalCoord updates and otherwise snap
             * the view back toward an older origin.
             */
            int dx_lep = signed_pixel_delta_to_lepton(dx);
            int dy_lep = signed_pixel_delta_to_lepton(dy);
            int cur_x = (int)Coord_X(Map.DesiredTacticalCoord) - dx_lep;
            int cur_y = (int)Coord_Y(Map.DesiredTacticalCoord) - dy_lep;

            int min_x = Cell_To_Lepton(Map.MapCellX);
            int min_y = Cell_To_Lepton(Map.MapCellY);
            int max_x = Cell_To_Lepton(Map.MapCellX + Map.MapCellWidth) - Map.TacLeptonWidth;
            int max_y = Cell_To_Lepton(Map.MapCellY + Map.MapCellHeight) - Map.TacLeptonHeight;
            cur_x = Bound(cur_x, min_x, max_x);
            cur_y = Bound(cur_y, min_y, max_y);

            Map.Set_Tactical_Position(XY_Coord(cur_x, cur_y));
            Map.Flag_To_Redraw(true);
        }
        g_last_x = gx;
        g_last_y = gy;

    } else {
        /* Still in TOUCH_DOWN or over UI - just track cursor */
        set_cursor(gx, gy);
    }
}

void Touch_Handle_Finger_Up(const SDL_Event& /*event*/)
{
    Uint64 held_ms = SDL_GetTicks() - g_down_time;

    if (g_state == TOUCH_DRAGGING) {
        /* Drag ended - no click */

    } else if (g_state == TOUCH_SELECTING) {
        if (g_lmouse_sent) {
            /* Band-box drag completed - release left button */
            inject_pointer_key(KN_LMOUSE | KN_RLSE_BIT);
        } else if (held_ms >= TOUCH_LONG_PRESS_MS) {
            /* Held still >=500ms without dragging -> right click */
            set_cursor(g_down_x, g_down_y);
            inject_pointer_key(KN_RMOUSE);
            inject_pointer_key(KN_RMOUSE | KN_RLSE_BIT);
        } else {
            /* Short hold, no drag -> left click */
            set_cursor(g_down_x, g_down_y);
            inject_pointer_key(KN_LMOUSE);
            inject_pointer_key(KN_LMOUSE | KN_RLSE_BIT);
        }

    } else if (held_ms >= TOUCH_LONG_PRESS_MS) {
        /* TOUCH_DOWN over UI held >=500ms -> right click (cancel production etc.) */
        set_cursor(g_down_x, g_down_y);
        inject_pointer_key(KN_RMOUSE);
        inject_pointer_key(KN_RMOUSE | KN_RLSE_BIT);

    } else {
        /* TOUCH_DOWN - short tap -> left click */
        set_cursor(g_down_x, g_down_y);
        inject_pointer_key(KN_LMOUSE);
        inject_pointer_key(KN_LMOUSE | KN_RLSE_BIT);
    }

    g_touch_lmouse_held = false;
    g_state = TOUCH_IDLE;
}

void Touch_Tick(void)
{
    /* Time-based transition: if finger held still past select timer,
     * enter selection mode even when no FINGER_MOTION events arrive. */
    if (g_state == TOUCH_DOWN) {
        Uint64 held_ms = SDL_GetTicks() - g_down_time;
        if (g_down_in_tactical && held_ms >= TOUCH_SELECT_MS) {
            g_state = TOUCH_SELECTING;
        }
    }
}

#endif /* __ANDROID__ */
