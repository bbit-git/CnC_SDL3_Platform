/*
 * td_stubs.cpp — Link-time stub implementations for platform functions.
 * These provide symbols so the engine links. Real implementations will
 * be connected to SDL3 incrementally.
 */

#include "function.h"
#include "key.h"
#include <cstdlib>
#include <cstdio>
#include <SDL3/SDL.h>
#include <cstring>
#ifdef __ANDROID__
#include "sdl3_touch.h"
#endif


/* Graphics rendering implementations moved to td_render.cpp */

/* Global mouse position (non-WIN32 KeyboardClass references these) */
int MouseQX = 0;
int MouseQY = 0;

/* ---- Keyboard/Mouse ---- */
static int _key_buffer[64];
static int _key_head = 0, _key_tail = 0;
int Get_Key_Num(void) {
    if (_key_head == _key_tail) return 0;
    int k = _key_buffer[_key_tail];
    _key_tail = (_key_tail + 1) % 64;
    return k;
}
/* TD_SDL_PumpEvents defined in td_sdl_entry.cpp */
extern void TD_SDL_PumpEvents(void);
int  Check_Key_Num(void) { TD_SDL_PumpEvents(); return (_key_head != _key_tail) ? _key_buffer[_key_tail] : 0; }
void Clear_KeyBuffer(void) { _key_head = _key_tail = 0; }
void Stuff_Key_Num(int key) { _key_buffer[_key_head] = key; _key_head = (_key_head + 1) % 64; }
int  KN_To_KA(int key) {
    /* Convert IBM PC scan code (KN_*) to ASCII (KA_*).
     * Strips modifier/release bits, maps scan code → ASCII. */
    static const char unshifted[] =
        "\0\x1b" "1234567890-=\b\t"       /* 0x00-0x0F */
        "qwertyuiop[]\r\0"                /* 0x10-0x1D */
        "asdfghjkl;'`\0"                  /* 0x1E-0x2A */
        "\\zxcvbnm,./\0*\0 ";             /* 0x2B-0x39 */
    static const char shifted[] =
        "\0\x1b" "!@#$%^&*()_+\b\t"
        "QWERTYUIOP{}\r\0"
        "ASDFGHJKL:\"~\0"
        "|ZXCVBNM<>?\0*\0 ";
    int scan = key & 0xFF;
    bool shift = (key & 0x100) != 0;  /* KN_SHIFT_BIT */
    if (scan < (int)sizeof(unshifted) - 1)
        return shift ? shifted[scan] : unshifted[scan];
    if (scan == 0xD3) return 127;  /* KN_DELETE → DEL */
    return 0;
}
int  KN_To_VK(int kn) { return kn; }
int  Key_Down(int key) {
    /* Query SDL3 keyboard state for the given key code */
    const bool *state = SDL_GetKeyboardState(NULL);
    if (!state) return 0;
    /* Map common KN_ codes to SDL scancodes */
    switch (key) {
        case KN_LSHIFT:
            return state[SDL_SCANCODE_LSHIFT] || state[SDL_SCANCODE_RSHIFT];
        case KN_LCTRL:
            return state[SDL_SCANCODE_LCTRL] || state[SDL_SCANCODE_RCTRL];
        case KN_LALT:
            return state[SDL_SCANCODE_LALT] || state[SDL_SCANCODE_RALT];
        case KN_LMOUSE: {
            bool held = (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) != 0;
#ifdef __ANDROID__
            held = held || g_touch_lmouse_held;
#endif
            return held ? 1 : 0;
        }
        case KN_RMOUSE: return (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) ? 1 : 0;
        case KN_MMOUSE: return (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE)) ? 1 : 0;
        case KN_ESC:    return state[SDL_SCANCODE_ESCAPE];
        case KN_RETURN: return state[SDL_SCANCODE_RETURN];
        case KN_SPACE:  return state[SDL_SCANCODE_SPACE];
        case KN_UP:     return state[SDL_SCANCODE_UP];
        case KN_DOWN:   return state[SDL_SCANCODE_DOWN];
        case KN_LEFT:   return state[SDL_SCANCODE_LEFT];
        case KN_RIGHT:  return state[SDL_SCANCODE_RIGHT];
        default: {
            /* KN codes for letters: KN_A=30, SDL_SCANCODE_A=4 */
            if (key >= 30 && key <= 55) return state[SDL_SCANCODE_A + (key - 30)];
            return 0;
        }
    }
}
/* Get_Mouse_X/Y in td_sdl_entry.cpp */
int  Check_Key(void) { return Check_Key_Num(); }
int  Get_Key(void) { return Get_Key_Num(); }
/* SHP frame header — duplicated here for forward reference (canonical def below) */
#pragma pack(push, 1)
typedef struct {
    uint16_t ShapeType;
    uint8_t  Height;
    uint16_t Width;
    uint8_t  OriginalHeight;
    uint16_t ShapeSize;
    uint16_t DataLength;
} Shape_Type;
#pragma pack(pop)

/* ---- Mouse cursor rendering ----
** Store cursor shape and hotspot. TD_SDL_Present draws it each frame.
** Original WWMouse saved/restored screen under cursor; SDL redraws fully. */
static int g_cursor_hotx = 0, g_cursor_hoty = 0;
static void const* g_cursor_shape = nullptr;
static bool g_mouse_visible = true;
static uint8_t g_cursor_pixels[64 * 64];
static int g_cursor_w = 0, g_cursor_h = 0;

/*
** Decompress the current mouse cursor shape into a static buffer.
** Called from Set_Mouse_Cursor. Stores decoded w*h pixel data
** ready for RGBA compositing in TD_SDL_Draw_Mouse_RGBA.
*/
/*
** Shape RLE decode: port of ASM_Set_Mouse_Cursor's ??normal_copy loop.
** SHP pixel data (after optional LCW decompression) is RLE encoded:
**   non-zero byte  → literal pixel value
**   zero byte + N  → N transparent (zero) pixels
*/
static void Shape_RLE_Decode(const uint8_t* src, uint8_t* dst, int pixel_count) {
    uint8_t* dp = dst;
    uint8_t* dp_end = dst + pixel_count;
    while (dp < dp_end) {
        uint8_t val = *src++;
        if (val != 0) {
            *dp++ = val;
        } else {
            int count = *src++;
            if (dp + count > dp_end) count = (int)(dp_end - dp);
            memset(dp, 0, count);
            dp += count;
        }
    }
}

static void TD_SDL_Decode_Cursor(void) {
    g_cursor_w = g_cursor_h = 0;
    if (!g_cursor_shape) return;

    const uint8_t* raw = (const uint8_t*)g_cursor_shape;
    uint16_t stype   = *(const uint16_t*)(raw);
    int      sh      = raw[2];
    int      sw      = *(const uint16_t*)(raw + 3);
    uint16_t shpsize = *(const uint16_t*)(raw + 6);
    uint16_t datalen = *(const uint16_t*)(raw + 8);

    if (sw <= 0 || sh <= 0 || sw > 64 || sh > 64) return;

    int hdr_size = (stype & 1) ? 10 + 16 : 10;
    const uint8_t* src_data = raw + hdr_size;
    int comp_size = shpsize - hdr_size;
    if (comp_size <= 0) return;

    int pixel_count = sw * sh;
    if (pixel_count > (int)sizeof(g_cursor_pixels)) return;

    memset(g_cursor_pixels, 0, pixel_count);
    if (stype & 2) {
        /* Type 2 (MAKESHAPE_NOCOMP): not LCW compressed, but still RLE encoded */
        Shape_RLE_Decode(src_data, g_cursor_pixels, pixel_count);
    } else {
        /* Type 0 (MAKESHAPE_NORMAL): LCW compressed RLE data.
        ** Step 1: LCW decompress → DataLength bytes of RLE data.
        ** Step 2: RLE decode → pixel_count raw pixels. */
        static uint8_t rle_buf[8192];
        unsigned long rle_len = LCW_Uncompress(src_data, rle_buf, comp_size,
                                               datalen ? datalen : sizeof(rle_buf));
        (void)rle_len;
        Shape_RLE_Decode(rle_buf, g_cursor_pixels, pixel_count);
    }
    g_cursor_w = sw;
    g_cursor_h = sh;

    /* Debug: count non-zero pixels (dump disabled — too noisy) */
}

void Show_Mouse(void) { g_mouse_visible = true; }
void Hide_Mouse(void) { g_mouse_visible = false; }
int  Get_Mouse_State(void) { return g_mouse_visible ? 0 : 1; }
void Set_Mouse_Cursor(int hotx, int hoty, void const* cursor) {
    g_cursor_hotx = hotx;
    g_cursor_hoty = hoty;
    g_cursor_shape = cursor;
    TD_SDL_Decode_Cursor();
    // DBG_GFX("Set_Mouse_Cursor: hot=%d,%d w=%d h=%d", hotx, hoty, g_cursor_w, g_cursor_h);
}
void Conditional_Hide_Mouse(int, int, int, int) { g_mouse_visible = false; }
void Conditional_Show_Mouse(void) { g_mouse_visible = true; }

/*
** Composite mouse cursor into RGBA buffer (not the 8-bit framebuffer).
** This avoids ghosting — VisiblePage is never modified.
*/
void TD_SDL_Draw_Mouse_RGBA(uint32_t* rgba, int buf_w, int buf_h,
                            const unsigned char* pal) {
    if (!g_mouse_visible || g_cursor_w <= 0 || g_cursor_h <= 0 || !pal) return;

    extern int g_mouse_x, g_mouse_y;
    int mx = g_mouse_x - g_cursor_hotx;
    int my = g_mouse_y - g_cursor_hoty;

    for (int row = 0; row < g_cursor_h; row++) {
        int dy = my + row;
        if (dy < 0 || dy >= buf_h) continue;
        for (int col = 0; col < g_cursor_w; col++) {
            int dx = mx + col;
            if (dx < 0 || dx >= buf_w) continue;
            uint8_t idx = g_cursor_pixels[row * g_cursor_w + col];
            if (idx != 0) {
                unsigned char r = pal[idx * 3 + 0] << 2;
                unsigned char g = pal[idx * 3 + 1] << 2;
                unsigned char b = pal[idx * 3 + 2] << 2;
                rgba[dy * buf_w + dx] = (0xFFu << 24) | (b << 16) | (g << 8) | r;
            }
        }
    }
}

/* ---- Palette ---- */
unsigned char _current_palette[768] = {};
unsigned char CurrentPalette[768] = {};
void  Set_Palette(void const* p) {
    if (p) {
        memcpy(_current_palette, p, 768);
        memcpy(CurrentPalette, p, 768);
    }
#ifdef DEBUG
    if (p) {
        unsigned char* pp = (unsigned char*)p;
        static int sp_count = 0;
        if (sp_count++ < 10) {
            fprintf(stderr, "Set_Palette: [0]=%d,%d,%d [1]=%d,%d,%d\n",
                    pp[0],pp[1],pp[2], pp[3],pp[4],pp[5]);
            fflush(stderr);
        }
    }
#endif
}
void* Get_Palette(void) { return _current_palette; }
/* LogicPage and Set_Logic_Page in td_render.cpp */

/* ---- Font ---- */
/* Font system implemented in td_render.cpp */
int FontXSpacing = 0;
int FontYSpacing = 0;

/* ---- Memory ---- */
void* Alloc(unsigned long size, int) { return calloc(1, size); }
void  Free(void* ptr) { free(ptr); }
void  Mem_Copy(void const* src, void* dst, unsigned long size) { memcpy(dst, src, size); }
/* _ShapeBuffer defined in engine/ra/modern.src/shape.cpp */
MemoryErrorHandlerType Memory_Error = nullptr;
void Memory_Error_Handler(void) {}
void* Resize_Alloc(void* ptr, unsigned long size) { return realloc(ptr, size); }

/* ---- Timer ---- */
TimerClass::TimerClass(unsigned long val, BOOL active) : Started(Platform_Get_Ticks60()), Accumulated((long)val), Active(active) {}
/* TickCount defined in engine/ra globals */

/* ---- Sound (moved to engine/libs/audio/sound.cpp) ---- */
/* Play_Sample, Stop_Sample, Sample_Status, etc. are now in libs/audio/sound.cpp.
 * They use Audio_Get_Renderer() instead of SDL3_Get_Audio_Renderer() directly.
 * Audio_Set_Renderer() is called from td_sdl_entry.cpp at startup. */
/* StreamLowImpact, SoundType defined in engine/ra globals */

/* ---- Palette / effects ---- */
void Fade_Palette_To(void const* palette, int, void (*callback)(void)) {
    /* Instant palette set — no fading animation yet */
    if (palette) Set_Palette(palette);
    if (callback) callback();
}
/* Build_Fading_Table, Make_Palette_Table moved to libs/graphics/fading.cpp */
/* Calculate_CRC moved to libs/math/math.cpp */

/* ---- Shape / animation / compression — moved to libs ---- */
/* WSA animation: libs/graphics/wsa.cpp */
/* SHP shapes + Buffer_Frame_To_Page: libs/graphics/shp.cpp */
/* LCW, XOR delta, Uncompress_Data, Load_Uncompress: libs/graphics/compress.cpp */

/* ---- Code moved to engine/libs/ (platform-independent) ---- */
/* libs/graphics/shp.cpp:      Buffer_Frame_To_Page, Extract_Shape, Get_Shape_* */
/* libs/graphics/wsa.cpp:      Open_Animation, Close_Animation, Animate_Frame */
/* libs/graphics/compress.cpp: LCW, XOR delta, Uncompress_Data, Load_Uncompress */
/* libs/graphics/fading.cpp:   Build_Fading_Table, Conquer_Build_Fading_Table */
/* libs/math/math.cpp:         Facing, Random, CRC, calcx/calcy, bit ops */
/* libs/compat/compat.cpp:     _makepath, _splitpath, strupr, strlwr, Asm_Interpolate */
/* libs/audio/sound.cpp:       Play_Sample, Stop_Sample, Sound_Callback */

void Prog_End(char const* msg, int) {
    if (msg) fprintf(stderr, "Prog_End: %s\n", msg);
    GameActive = false;
}

/* ---- Video / misc ---- */
int Reverse_Long(int v) { return v; }
int Swap_Long(int v) { return v; }
BOOL Set_Video_Mode(HWND, int, int, int) { return TRUE; }
void Reset_Video_Mode(void) {}
int Clip_Rect(int*, int*, int*, int*, int, int) { return 0; }
void CCDebugString(const char* s) { if (s) fprintf(stderr, "%s", s); }
void CCDebugString(char* s) { CCDebugString((const char*)s); }
void Smart_Printf(char*, ...) {}
int CachedIconsDrawn = 0;
int UnCachedIconsDrawn = 0;
void* OverlappedVideoBlits = nullptr;
AllSurfacesClass AllSurfaces = {0};

/* ---- Monochrome debug ---- */
/* Mono_* functions provided by RA engine */

/* ---- Network stubs ---- */
void Shutdown_Network(void) {}
void Destroy_Connection(int, int) {}
int Process_Global_Packet(void*, void*) { return 0; }
uint32_t Compute_Name_CRC(char*) { return 0; }
void Check_For_Focus_Loss(void) {}
bool Init_Network(void) { return false; }
bool Remote_Connect(void) { return false; }
/* Select_Serial_Dialog, Com_*_Dialog defined in engine/ra sources */

/* ---- Keyboard class instances ---- */
/* KeyboardClass inherits WWKeyboardClass — use ONE instance for both
   Keyboard (engine) and _Kbd (platform input). */
static KeyboardClass _Keyboard_instance;
WWKeyboardClass* _Kbd = &_Keyboard_instance;
extern KeyboardClass* Keyboard;
static WinTimerClass _WinTimer_instance;
static void __attribute__((constructor)) init_startup_globals(void) {
    Keyboard = &_Keyboard_instance;
    WindowsTimer = &_WinTimer_instance;
}
/* DDEServer defined in engine/ra ccdde.cpp */

/* ---- DirectSound stubs ---- */
LPDIRECTSOUND SoundObject = nullptr;
LPDIRECTSOUNDBUFFER PrimaryBufferPtr = nullptr;

/* ---- ModeX / misc no-ops ---- */
extern "C" void ModeX_Blit(GraphicBufferClass*) {}
void Colour_Debug(int) {}
void Uninit_Game(void) {}
int TotalLocks = 0;
void Modem_Signoff(void) {}
void Log_Event(char const*, ...) {}

/* Window system */
int Window = 0;
void Change_Window(int w) { Window = w; }

int VQPaletteChange = 0;
/* Get_Digi_Handle in RA audio.cpp */

/* Audio renderer integration */
#include "audio_renderer.h"
static AudioRendererInterface* g_audio_renderer = nullptr;
void Audio_Set_Renderer(AudioRendererInterface* r) { g_audio_renderer = r; }
AudioRendererInterface* Audio_Get_Renderer(void) { return g_audio_renderer; }

/* Misc assembly stubs */
long Get_EAX(void) { return 0; }
void Check_VQ_Palette_Set(void) {}

/* VQA decoder direct file I/O wrappers */
int  ccfile_read(CCFileClass* f, void* buf, int nbytes) { return f->Read(buf, nbytes); }
int  ccfile_seek(CCFileClass* f, long offset, int whence) { return f->Seek(offset, whence); }
bool ccfile_open_read(CCFileClass* f) { return f->Open(READ); }
void ccfile_close(CCFileClass* f) { f->Close(); }
bool ccfile_is_available(CCFileClass* f) { return f->Is_Available(); }

void* vqa_open_file(const char* filename) {
    CCFileClass* f = new CCFileClass((char*)filename);
    if (f && f->Open(READ)) return f;
    delete f;
    return nullptr;
}

void const* MixFile_Retrieve(const char* filename) {
    return MixFileClass<CCFileClass>::Retrieve(filename);
}

void vqa_close_file(void* file) {
    CCFileClass* f = (CCFileClass*)file;
    if (f) { f->Close(); delete f; }
}

/* ---- Score/multiplayer/misc stubs ---- */
/* Do_The_Internet_Menu_Thang, Server, SampleType etc. defined in RA engine globals */
void Check_From_WChat(char*) {}
void Hex_Dump_Data(char*, int) {}
IDirectDraw* DirectDrawObject = nullptr;
DDCAPS video_capabilities = {};
unsigned long PlanetWestwoodStartTime = 0;
int CPUType = 0;
HANDLE ProgramInstance = nullptr;
HWND MainWindow = nullptr;

/* Globals */
long RandNumb = 0;
int __nheapbeg = 0;

/* ---- Linker stubs for excluded subsystems ---- */

/* Assert */
void Assert_Failure(char* expr, int line, char* file) {
    fprintf(stderr, "ASSERT FAILED: %s at %s:%d\n", expr, file, line);
}

/* Emergency exit */
void Emergency_Exit(int code) { exit(code); }

/* DLL/GlyphX remastered stubs */
bool DLLSave(Pipe&) { return false; }
bool DLLLoad(Straw&) { return false; }
void DLL_Code_Pointers(void) {}
void DLL_Decode_Pointers(void) {}
void DLL_Draw_Intercept(int, int, int, int, int, int, ObjectClass const*, DirType, long, char const*, char) {}
void DLL_Draw_Pip_Intercept(ObjectClass const*, int) {}
int DLL_Export_Get_Input_Key_State(KeyNumType key) { return Key_Down(key); }
void Display_Briefing_Text_GlyphX(void) {}
void GlyphX_Assign_Houses(void) {}
int GlyphXClientSidebarWidthInLeptons = 0;
void GlyphX_Debug_Print(char const*) {}
bool Is_Legacy_Render_Enabled(void) { return true; }
void Logic_Switch_Player_Context(HouseClass*) {}
void Logic_Switch_Player_Context(ObjectClass*) {}
extern bool Debug_Quiet;
extern int  Get_Digi_Handle(void);

static long RA_MixFileHandler(VQAHandle* vqa, long action, void* buffer, long nbytes)
{
    CCFileClass* file = reinterpret_cast<CCFileClass*>(static_cast<uintptr_t>(vqa->VQAio));
    long error = 0;

    switch (action) {
        case VQACMD_READ:
            error = (file->Read(buffer, (unsigned short)nbytes) != (unsigned short)nbytes);
            break;
        case VQACMD_WRITE:
            error = 1;
            break;
        case VQACMD_SEEK:
            error = (file->Seek(nbytes, SEEK_CUR) == -1);
            break;
        case VQACMD_OPEN:
            file = new CCFileClass((char*)buffer);
            if (file != NULL && file->Is_Available()) {
                error = file->Open((char*)buffer, READ);
                if (error != -1) {
                    vqa->VQAio = static_cast<decltype(vqa->VQAio)>(reinterpret_cast<uintptr_t>(file));
                    error = 0;
                } else {
                    delete file;
                    error = 1;
                }
            } else {
                delete file;
                error = 1;
            }
            break;
        case VQACMD_CLOSE:
            file->Close();
            delete file;
            vqa->VQAio = 0;
            error = 0;
            break;
        case VQACMD_INIT:
        case VQACMD_CLEANUP:
        default:
            error = 0;
            break;
    }
    return error;
}

void Play_Movie_GlyphX(char const* name, ThemeType theme, bool immediate)
{
    if (!name) return;
    if ((name[0] == 'x' || name[0] == 'X') && name[1] == 0) return;

    char fullname[_MAX_FNAME + _MAX_EXT];
    _makepath(fullname, NULL, NULL, name, ".VQA");

    if (!CCFileClass(fullname).Is_Available()) return;

    Hide_Mouse();
    Theme.Queue_Song(theme);
    BlackPalette.Set(FADE_PALETTE_MEDIUM);
    VisiblePage.Clear();
    Keyboard->Clear();

    VQAConfig config;
    memset(&config, 0, sizeof(config));
    config.ImageWidth  = 320;
    config.ImageHeight = 200;
    config.ImageBuf    = (unsigned char*)SysMemPage.Get_Offset();
    config.DrawFlags   = VQACFGF_BUFFER;

    if (!Debug_Quiet && Get_Digi_Handle() != -1) {
        config.OptionFlags |= VQAOPTF_AUDIO;
    }

    VQAHandle* vqa = VQA_Alloc();
    if (vqa) {
        VQA_Init(vqa, (void*)RA_MixFileHandler);
        if (VQA_Open(vqa, fullname, &config) == 0) {
            VQA_Play(vqa, VQAMODE_RUN);
            VQA_Close(vqa);
        }
        VQA_Free(vqa);
    }

    VisiblePage.Clear();
    Show_Mouse();
}
bool UseGlyphXStartLocations = false;
void* Get_Current_Context_Sidebar(HouseClass*) { return nullptr; }

/* Networking globals/stubs in ra_stubs.cpp */

/* On_* event callbacks (remastered DLL hooks) */
void On_Achievement_Event(HouseClass const*, char const*, char const*) {}
void On_Defeated_Message(char const*, float) {}
void On_Message(char const*, float, long long) {}
void On_Ping(HouseClass const*, COORDINATE) {}
void On_Sound_Effect(int, int, COORDINATE, int) {}
void On_Special_Weapon_Targetting(HouseClass const*, SpecialWeaponType) {}
void On_Speech(int, HouseClass*) {}
void On_Update_Map_Cell(int, int, char const*) {}

/* DDEServer defined in ra_stubs.cpp */

/* WOL text string stubs — must be extern char[] arrays, not char* pointers!
** wolstrng.h declares them as extern const char NAME[]; so the symbol
** address IS the string data. A char* would give garbage when dereferenced.
** In C++, const at namespace scope has internal linkage by default — extern
** is required here to produce an externally-visible symbol. */
extern const char TXT_WOL_ACCEPT_DRAW[]          = "Accept Draw";
extern const char TXT_WOL_ACCEPT_DRAW_CONFIRM[]  = "Accept Draw (Confirm)";
extern const char TXT_WOL_AM_MISSIONS[]          = "Aftermath Missions";
extern const char TXT_WOL_CS_MISSIONS[]          = "Counterstrike Missions";
extern const char TXT_WOL_DRAW[]                 = "Draw";
extern const char TXT_WOL_PROPOSE_DRAW[]         = "Propose Draw";
extern const char TXT_WOL_PROPOSE_DRAW_CONFIRM[] = "Propose Draw (Confirm)";
extern const char TXT_WOL_RETRACT_DRAW[]         = "Retract Draw";
void Spawn_WChat(bool) {}
/* SpawnedFromWChat, Server declared in RA engine globals */

/* LZO compression — real implementations in lzopipe.cpp / lzostraw.cpp */

/* TcpipManagerClass — excluded from build (tcpip.cpp), stubs not needed */

/* LCW compression */
extern "C" int LCW_Comp(void const*, void*, int) { return 0; }

/* Set_Palette — RA overload with non-const void*; forward to the main one */
void Set_Palette(void* palette) {
    Set_Palette((void const*)palette);
}

/* TFixedIHeapClass<BuildChoiceClass> — private member, stubs in house.cpp */

/* WWKeyboardClass — circular key buffer fed by SDL3 input */
#include "keyboard.h"

/* Platform event pump — registered by sdl3_entry.cpp */
static void (*s_pump_func)(void) = nullptr;
void Platform_Set_PumpEvents(void (*fn)(void)) { s_pump_func = fn; }
void Platform_PumpEvents(void) { if (s_pump_func) s_pump_func(); }

static void kbd_pump(void) {
    if (s_pump_func) s_pump_func();
}

WWKeyboardClass::WWKeyboardClass() : Head(0), Tail(0), MouseQX(0), MouseQY(0) {
    memset(Buffer, 0, sizeof(Buffer));
    memset(KeyState, 0, sizeof(KeyState));
}

unsigned short WWKeyboardClass::Check(void) const {
    kbd_pump();
    if (Head == Tail) return 0;
    return Buffer[Head];
}

unsigned short WWKeyboardClass::Get(void) {
    kbd_pump();
    while (Head == Tail) {
        kbd_pump();
        SDL_Delay(1);
    }
    unsigned short key = Buffer[Head];
    Head = (Head + 1) & 255;
    return key;
}

bool WWKeyboardClass::Put(unsigned short key) {
    int next = (Tail + 1) & 255;
    if (next == Head) return false;   /* buffer full */
    Buffer[Tail] = key;
    Tail = next;

    /* Track key state for Down() */
    unsigned short vk = key & 0xFF;
    if (key & KN_RLSE_BIT) {
        KeyState[vk] = 0;
    } else {
        KeyState[vk] = 1;
    }
    return true;
}

void WWKeyboardClass::Clear(void) { Head = Tail = 0; }

char WWKeyboardClass::To_ASCII(unsigned short key) {
    if (key & WWKEY_RLS_BIT) return '\0';
    unsigned short vk = key & 0xFF;
    if (vk >= 'A' && vk <= 'Z') {
        if (key & KN_SHIFT_BIT) return (char)vk;
        return (char)(vk + 32);
    }
    if (vk >= '0' && vk <= '9') return (char)vk;
    if (vk == VK_SPACE) return ' ';
    if (vk == VK_RETURN) return '\r';
    if (vk == VK_BACK) return '\b';
    if (vk == VK_TAB) return '\t';
    if (vk == VK_ESCAPE) return '\x1b';
    return 0;
}

bool WWKeyboardClass::Down(unsigned short key) {
    kbd_pump();
    return KeyState[key & 0xFF] != 0;
}

bool WWKeyboardClass::Message_Handler(HWND, UINT, UINT, LONG) { return false; }

/* TurretClass vtable — forward declare to satisfy linker */
#include "turret.h"
