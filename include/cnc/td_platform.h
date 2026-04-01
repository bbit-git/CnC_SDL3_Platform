/*
 * td_platform.h — Master platform abstraction for the modernized TD engine.
 *
 * Replaces: windows.h, watcom.h, wwlib32.h, dos.h, mem.h, direct.h,
 *           process.h, new.h, vqa32 headers, modem.h, fast.h, commlib.h,
 *           conio.h, i86.h, and all Watcom #pragma aux inline assembly.
 *
 * Provides portable type definitions, function stubs, and class declarations
 * that allow the preserved C&C engine code to compile on Linux/Android.
 */
#pragma once

/* ---- Standard C/C++ headers ---- */
#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <ctime>
#include <climits>
#include <cerrno>
#include <cassert>
#include <cstdarg>


/* ---- Debug trace macro ---- */
#include "dbg.h"
#include <string.h>

/*
 * Suppress the POSIX index()/rindex() functions from <strings.h>.
 * These shadow local variables named "index" throughout the preserved source.
 * We redefine them before any system header can declare them, then undef after.
 */
#define index td_suppressed_index
#define rindex td_suppressed_rindex
#include <strings.h>
#undef index
#undef rindex
#include <stdlib.h>
#include <stdio.h>

/* ---- Windows type stubs ---- */
typedef int             BOOL;
typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;  /* LP64: 8 bytes — some code stores pointers in DWORD */
typedef long            LONG;   /* LP64: 8 bytes — some code stores pointers in LONG */
typedef unsigned int    UINT;
typedef short           SHORT;
typedef unsigned short  USHORT;
typedef unsigned long   ULONG;
typedef char            CHAR;
typedef unsigned char   UCHAR;
typedef void*           LPVOID;
typedef const void*     LPCVOID;
typedef char*           LPSTR;
typedef const char*     LPCSTR;
typedef LPCSTR          LPCTSTR;
typedef BYTE*           LPBYTE;
typedef WORD*           LPWORD;
typedef DWORD*          LPDWORD;
typedef LONG*           LPLONG;

typedef void*           HANDLE;
typedef void*           HWND;
typedef void*           HINSTANCE;
typedef void*           HDC;
typedef void*           HPALETTE;
typedef UINT            WPARAM;
typedef LONG            LPARAM;
typedef LONG            LRESULT;
typedef LONG            HRESULT;

typedef BOOL (*DLGPROC)(HWND, UINT, WPARAM, LPARAM);

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef VOID
#define VOID void
#endif
#ifndef __cdecl
#define __cdecl
#endif
#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef WINAPI
#define WINAPI
#endif
#ifndef FAR
#define FAR
#endif
#ifndef NEAR
#define NEAR
#endif
#ifndef _pascal
#define _pascal
#endif

/* ---- Common macros ---- */
#ifndef MAKEWORD
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#endif
#ifndef MAKELONG
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#endif
#ifndef MAKE_LONG
#define MAKE_LONG(a, b) MAKELONG(a, b)
#endif
#ifndef LOWORD
#define LOWORD(l) ((WORD)((DWORD)(l) & 0xffff))
#endif
#ifndef HIWORD
#define HIWORD(l) ((WORD)(((DWORD)(l) >> 16) & 0xffff))
#endif
#ifndef LOW_WORD
#define LOW_WORD(l) LOWORD(l)
#endif
#ifndef HIGH_WORD
#define HIGH_WORD(l) HIWORD(l)
#endif
#ifndef LOBYTE
#define LOBYTE(w) ((BYTE)((WORD)(w) & 0xff))
#endif
#ifndef HIBYTE
#define HIBYTE(w) ((BYTE)(((WORD)(w) >> 8) & 0xff))
#endif
#ifndef RGB
#define RGB(r,g,b) ((DWORD)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#endif

#ifndef max
#define max(a,b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a,b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef Max
#define Max max
#endif
#ifndef Min
#define Min min
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef _MAX_FNAME
#define _MAX_FNAME 256
#endif
#ifndef _MAX_EXT
#define _MAX_EXT 256
#endif
#ifndef _MAX_PATH
#define _MAX_PATH MAX_PATH
#endif
#ifndef _MAX_DRIVE
#define _MAX_DRIVE 3
#endif
#ifndef _MAX_DIR
#define _MAX_DIR 256
#endif

/* ---- Rect/Point ---- */
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { LONG x, y; } POINT;

/* ---- Path manipulation ---- */
void _makepath(char* path, const char* drive, const char* dir, const char* fname, const char* ext);
void _splitpath(const char* path, char* drive, char* dir, char* fname, char* ext);

/* ---- File access mode constants ---- */
#ifndef _READ
#define _READ   1
#define _WRITE  2
#endif

/* ---- Base file class ---- */
#include "wwfile.h"

/* ---- Keyboard constants ---- */
#define  KeyNumType	int
#define  KeyASCIIType	int

#ifndef KN_BUTTON
#define KN_BUTTON     0x8000
#define KN_RLSE_BIT   0x4000
#define WWKEY_VK_BIT  0x1000
#define KN_LMOUSE     0x1001  /* VK_LBUTTON | WWKEY_VK_BIT */
#define KN_RMOUSE     0x1002  /* VK_RBUTTON | WWKEY_VK_BIT */
#define KN_MMOUSE     0x1004  /* VK_MBUTTON | WWKEY_VK_BIT */
#define KN_ACTION_MENU 0x1005 /* Custom action menu */
#define KN_NONE       0
#define KN_UP         200
#define KN_DOWN       208
#define KN_LEFT       203
#define KN_RIGHT      205
#define KN_RETURN     28
#define KN_ESC        1
#define KN_SPACE      57
#define KN_BACKSPACE  14
#define KN_TAB        15
#define KN_DELETE     211
#define KN_HOME       199
#define KN_END        207
#define KN_PGUP       201
#define KN_PGDN       209
#define KN_LSHIFT     42
#define KN_RSHIFT     54
#define KN_LCTRL      29
#define KN_RCTRL      157
#define KN_LALT       56
#define KN_RALT       184
#define KN_Q          16
#define KN_F1         59
#define KN_F2         60
#define KN_F3         61
#define KN_F4         62
#define KN_F5         63
#define KN_F6         64
#define KN_F7         65
#define KN_F8         66
#define KN_F9         67
#define KN_F10        68
#define KN_F11        87
#define KN_F12        88
#define KN_GRAVE      41
#define KN_INSERT     210

/* Additional scan codes for letter keys */
#define KN_A          30
#define KN_B          48
#define KN_C          46
#define KN_D          32
#define KN_E          18
#define KN_F          33
#define KN_G          34
#define KN_H          35
#define KN_I          23
#define KN_J          36
#define KN_K          37
#define KN_L          38
#define KN_M          50
#define KN_N          49
#define KN_O          24
#define KN_P          25
#define KN_R          19
#define KN_S          31
#define KN_T          20
#define KN_U          22
#define KN_V          47
#define KN_W          17
#define KN_X          45
#define KN_Y          21
#define KN_Z          44
#define KN_1          2
#define KN_2          3
#define KN_3          4
#define KN_4          5
#define KN_5          6
#define KN_6          7
#define KN_7          8
#define KN_8          9
#define KN_9          10
#define KN_0          11
#define KN_SLASH      53
#define KN_KEYPAD_ASTERISK 55

/* Modifier bit flags */
#define KN_SHIFT_BIT  0x0100
#define KN_CTRL_BIT   0x0200
#define KN_ALT_BIT    0x0400

/* WWKEY modifier bits */
#define WWKEY_SHIFT_BIT 0x0100
#define WWKEY_CTRL_BIT  0x0200
#define WWKEY_ALT_BIT   0x0400

/* Virtual key codes (Win32 VK_* mapped to scan codes) */
#define VK_HOME       KN_HOME
#define VK_END        KN_END
#define VK_UP         KN_UP
#define VK_DOWN       KN_DOWN
#define VK_LEFT       KN_LEFT
#define VK_RIGHT      KN_RIGHT
#define VK_RETURN     KN_RETURN
#define VK_ESCAPE     KN_ESC
#define VK_SPACE      KN_SPACE
#define VK_F1         KN_F1
#define VK_F2         KN_F2
#define VK_F3         KN_F3
#define VK_F4         KN_F4
#define VK_F5         KN_F5
#define VK_F6         KN_F6
#define VK_F7         KN_F7
#define VK_F8         KN_F8
#define VK_F9         KN_F9
#define VK_F10        KN_F10
#define VK_F11        KN_F11
#define VK_F12        KN_F12
#define VK_A          KN_A
#define VK_B          KN_B
#define VK_C          KN_C
#define VK_D          KN_D
#define VK_E          KN_E
#define VK_F          KN_F
#define VK_G          KN_G
#define VK_H          KN_H
#define VK_I          KN_I
#define VK_J          KN_J
#define VK_K          KN_K
#define VK_L          KN_L
#define VK_M          KN_M
#define VK_N          KN_N
#define VK_O          KN_O
#define VK_P          KN_P
#define VK_Q          KN_Q
#define VK_R          KN_R
#define VK_S          KN_S
#define VK_T          KN_T
#define VK_U          KN_U
#define VK_V          KN_V
#define VK_W          KN_W
#define VK_X          KN_X
#define VK_Y          KN_Y
#define VK_Z          KN_Z
#define VK_1          KN_1
#define VK_2          KN_2
#define VK_3          KN_3
#define VK_4          KN_4
#define VK_5          KN_5
#define VK_6          KN_6
#define VK_7          KN_7
#define VK_8          KN_8
#define VK_9          KN_9
#define VK_0          KN_0

int KN_To_VK(int kn);
#endif

#ifndef KA_RETURN
#define KA_RETURN     13
#define KA_BACKSPACE  8
#define KA_ESC        27
#define KA_TILDA      '~'
#define KA_DELETE     127
#define KA_SPACE      32
#endif

/* ---- Color palette indices (matches WIN32LIB/WWSTD.H ColorType) ---- */
enum {
    TBLACK = 0, PURPLE = 1, CYAN = 2, GREEN = 3, LTGREEN = 4,
    YELLOW = 5, PINK = 6, BROWN = 7, RED = 8, LTCYAN = 9,
    LTBLUE = 10, BLUE = 11, BLACK = 12, GREY = 13, LTGREY = 14, WHITE = 15
};
#define DKGREEN GREEN
#define DKBLUE  BLUE
#define GRAY    GREY
#define DKGREY  GREY
#define DKGRAY  GREY
#define LTGRAY  LTGREY

/* ---- ShapeFlags_Type (needed before DEFINES.H) ---- */
typedef enum ShapeFlags_Type {
    SHAPE_NORMAL = 0x0000, SHAPE_HORZ_REV = 0x0001, SHAPE_VERT_REV = 0x0002,
    SHAPE_SCALING = 0x0004, SHAPE_VIEWPORT_REL = 0x0010, SHAPE_WIN_REL = 0x0010,
    SHAPE_CENTER = 0x0020, SHAPE_FADING = 0x0100, SHAPE_PREDATOR = 0x0200,
    SHAPE_COMPACT = 0x0400, SHAPE_PRIORITY = 0x0800, SHAPE_GHOST = 0x1000,
    SHAPE_SHADOW = 0x2000, SHAPE_PARTIAL = 0x4000, SHAPE_COLOR = 0x8000
} ShapeFlags_Type;

/* ---- Utility templates ---- */
template <class T> inline T ABS(T value) { return (value < 0) ? -value : value; }
template <class T> inline T MIN(T lhs, T rhs) { return (rhs < lhs) ? rhs : lhs; }
template <class T> inline T MAX(T lhs, T rhs) { return (lhs < rhs) ? rhs : lhs; }
template <class T, class U> inline T MIN(T lhs, U rhs) { return ((int)rhs < (int)lhs) ? (T)rhs : lhs; }
template <class T, class U> inline T MAX(T lhs, U rhs) { return ((int)lhs < (int)rhs) ? (T)rhs : lhs; }

/* ---- Non-standard string functions ---- */
#ifndef stricmp
#define stricmp strcasecmp
#endif
#ifndef strnicmp
#define strnicmp strncasecmp
#endif

char* strupr(char* s);
char* strlwr(char* s);

/* ---- Graphics classes ---- */
enum GBC_Enum { GBC_NONE = 0, GBC_VIDEOMEM = 1, GBC_VISIBLE = 2 };

class GraphicViewPortClass;

class GraphicBufferClass {
public:
    GraphicBufferClass();
    GraphicBufferClass(int w, int h, void* buffer = nullptr, long size = 0);
    GraphicBufferClass(int w, int h, GBC_Enum flags) : GraphicBufferClass(w, h, nullptr, 0) { (void)flags; }
    virtual ~GraphicBufferClass();

    void* Get_Buffer() const { return Buffer; }
    int   Get_Width() const { return Width; }
    int   Get_Height() const { return Height; }
    int   Get_Pitch() const { return 0; }  /* extra padding beyond Width+XAdd (0 for non-DirectDraw) */
    int   Get_XPos() const { return XPos; }
    int   Get_YPos() const { return YPos; }
    int   Get_XAdd() const { return Pitch - Width; }
    int   Get_Full_Pitch() const { return Pitch; }  /* actual byte stride per row */
    long  Get_Size() const { return (long)Pitch * Height; }
    BOOL  Lock() { LockCount++; return TRUE; }
    BOOL  Unlock() { if (LockCount > 0) LockCount--; return TRUE; }
    int   Get_LockCount() const { return LockCount; }
    int   Get_IsDirectDraw() const { return 0; }
    void* Get_Offset() const { return Buffer; }
    GraphicViewPortClass* Get_Graphic_Buffer() { return (GraphicViewPortClass*)this; }
    operator GraphicViewPortClass&() { return *reinterpret_cast<GraphicViewPortClass*>(this); }

    void Init(int w, int h, void* buffer, long size, int pitch = 0);
    void Clear(unsigned char color = 0);
    void Put_Pixel(int x, int y, unsigned char color);
    unsigned char Get_Pixel(int x, int y);
    void Fill_Rect(int x1, int y1, int x2, int y2, unsigned char color);
    int  Print(char const* text, int x, int y, int fcolor, int bcolor = 0);
    void Draw_Line(int x1, int y1, int x2, int y2, unsigned char color);
    void Draw_Rect(int x1, int y1, int x2, int y2, unsigned char color);
    unsigned long Blit(GraphicViewPortClass& dest, int sx=0, int sy=0, int dx=0, int dy=0, int w=-1, int h=-1, BOOL trans=FALSE);
    unsigned long Blit(GraphicBufferClass& dest, int sx=0, int sy=0, int dx=0, int dy=0, int w=-1, int h=-1, BOOL trans=FALSE);
    void Scale(GraphicViewPortClass& dest, int sx, int sy, int dx, int dy, int sw, int sh, int dw, int dh, BOOL trans=FALSE, char const* remap=nullptr);
    void Draw_Stamp(void const* icondata, int icon, int x, int y, void const* remap, int window = 0);
    void Texture_Fill_Rect(int x1, int y1, int w, int h, unsigned char* pattern, int pw, int ph);

protected:
    void* Buffer;
    int   Width, Height, Pitch;
    int   XPos, YPos;
    int   LockCount;
    BOOL  IsAllocated;
};

class GraphicViewPortClass : public GraphicBufferClass {
public:
    GraphicViewPortClass();
    GraphicViewPortClass(GraphicBufferClass* gbuffer, int x, int y, int w, int h);
    virtual ~GraphicViewPortClass();
    void Put_Pixel(int x, int y, unsigned char color);
    unsigned char Get_Pixel(int x, int y);
    void Clear(unsigned char color = 0);
    void Fill_Rect(int x1, int y1, int x2, int y2, unsigned char color);
    void Remap(int x1, int y1, int x2, int y2, void const* remap);
    long To_Buffer(int x, int y, int w, int h, void* buffer, long size);
    void Draw_Line(int x1, int y1, int x2, int y2, unsigned char color);
    void Draw_Rect(int x1, int y1, int x2, int y2, unsigned char color);
    int  Print(char const* text, int x, int y, int fcolor, int bcolor = 0);
    unsigned long Blit(GraphicViewPortClass& dest, int sx=0, int sy=0, int dx=0, int dy=0, int w=-1, int h=-1, BOOL trans=FALSE);
    void Scale(GraphicViewPortClass& dest, int sx, int sy, int dx, int dy, int sw, int sh, int dw, int dh, BOOL trans=FALSE, char const* remap=nullptr);
    void Draw_Stamp(void const* icondata, int icon, int x, int y, void const* remap, int window = 0);
    void Texture_Fill_Rect(int x1, int y1, int x2, int y2, unsigned char* pattern, int pw, int ph);
};

class BufferClass {
public:
    BufferClass(void* buffer = nullptr, long size = 0);
    BufferClass(long size);
    ~BufferClass();
    void* Get_Buffer() const { return Buffer; }
    long  Get_Size() const { return Size; }
protected:
    void* Buffer;
    long  Size;
    BOOL  IsAllocated;
};

/* ---- Palette ---- */
void  Set_Palette(void const* palette);
void* Get_Palette(void);
GraphicViewPortClass* Set_Logic_Page(GraphicViewPortClass& page);
GraphicViewPortClass* Set_Logic_Page(GraphicViewPortClass* page);
GraphicViewPortClass* Set_Logic_Page(GraphicBufferClass& page);
GraphicViewPortClass* Set_Logic_Page(GraphicBufferClass* page);
extern GraphicViewPortClass* LogicPage;

/* ---- Font / text ---- */
void* Set_Font(void const* font);
int   Char_Pixel_Width(char c);
int   String_Pixel_Width(char const* text);
int   Font_Height(void);
void  Set_Font_Palette_Range(void const* palette, int start, int end);
#define Set_Font_Palette(a) Set_Font_Palette_Range(a, 0, 15)
extern int FontXSpacing;
extern int FontHeight;
void const* Get_Font_Palette_Ptr(void);
extern int FontYSpacing;
extern void* FontPtr;

#ifndef TD_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR
#ifdef __ANDROID__
#define TD_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR 3
#define TD_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR 2
#else
#define TD_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR 1
#define TD_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR 1
#endif
#endif

inline int Default_Text_Button_Height(void)
{
    const int base_height = FontHeight + FontYSpacing + 2;
    return (base_height * TD_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR
        + TD_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR - 1)
        / TD_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR;
}

inline int Default_Menu_Line_Height(int skip)
{
    const int text_height = FontHeight + skip;
    const int button_height = Default_Text_Button_Height();
    return (text_height > button_height) ? text_height : button_height;
}

/* ---- Platform event pump (set by platform layer at init) ---- */
void Platform_Set_PumpEvents(void (*fn)(void));
void Platform_PumpEvents(void);

/* ---- Keyboard / mouse ---- */
int  Get_Key_Num(void);
int  Check_Key_Num(void);
int  KN_To_KA(int key);
void Clear_KeyBuffer(void);
int  Key_Down(int key);
int  Get_Mouse_X(void);
int  Get_Mouse_Y(void);
int  Check_Key(void);
int  Get_Key(void);
void Show_Mouse(void);
void Hide_Mouse(void);
int  Get_Mouse_State(void);

class WWMouseClass {
public:
    void Show_Mouse() {}
    void Hide_Mouse() {}
    void Conditional_Show_Mouse(int, int, int, int) {}
    void Conditional_Hide_Mouse(int, int, int, int) {}
    int  Get_Mouse_X() { return 0; }
    int  Get_Mouse_Y() { return 0; }
    void Set_Cursor(int, int, void const*) {}
    void Override_Cursor(int, int, void const*) {}
    void Revert_Cursor() {}
    void Erase_Mouse(GraphicViewPortClass&, int = 0) {}
    void Draw_Mouse(GraphicViewPortClass&) {}
};

class WWKeyboardClass {
public:
    int  Check() { extern int Check_Key_Num(void); return Check_Key_Num(); }
    int  Get() { extern int Get_Key_Num(void); return Get_Key_Num(); }
    int  To_ASCII(int key) {
        /* Convert IBM PC scan code (KN_*) to ASCII character.
         * Strips modifier/release bits, maps scan code → ASCII. */
        static const char unshifted[] =
            "\0\x1b" "1234567890-=\b\t"       /* 0x00-0x0F */
            "qwertyuiop[]\r\0"                /* 0x10-0x1D (1C=return, 1D=ctrl) */
            "asdfghjkl;'`\0"                  /* 0x1E-0x2A (2A=lshift) */
            "\\zxcvbnm,./\0*\0 ";             /* 0x2B-0x39 (39=space) */
        static const char shifted[] =
            "\0\x1b" "!@#$%^&*()_+\b\t"
            "QWERTYUIOP{}\r\0"
            "ASDFGHJKL:\"~\0"
            "|ZXCVBNM<>?\0*\0 ";
        int scan = key & 0xFF;
        bool shift = (key & KN_SHIFT_BIT) != 0;
        if (scan < (int)sizeof(unshifted) - 1) {
            return shift ? shifted[scan] : unshifted[scan];
        }
        return 0;
    }
    int  Down(int key) { extern int Key_Down(int); return Key_Down(key); }
    void Clear() { extern void Clear_KeyBuffer(void); Clear_KeyBuffer(); }
    int  Mouse_X() { return 0; }
    int  Mouse_Y() { return 0; }
    int  MouseQX = 0;
    int  MouseQY = 0;
};

/* ---- Memory ---- */
void* Alloc(unsigned long size, int method = 0);
void  Free(void* ptr);
/* Overloaded new with memory flags (MEM_CLEAR, MEM_REAL) */
inline void* operator new(size_t size, int flags) { (void)flags; return calloc(1, size); }
inline void* operator new[](size_t size, int flags) { (void)flags; return calloc(1, size); }
inline void operator delete(void* p, int) { free(p); }
inline void operator delete[](void* p, int) { free(p); }
inline void Free(void const* ptr) { Free(const_cast<void*>(ptr)); }
void  Mem_Copy(void const* src, void* dst, unsigned long size);

extern "C" {
extern long _ShapeBufferSize;
extern char* _ShapeBuffer;
}
#define ShapeBufferSize _ShapeBufferSize
#define ShapeBuffer _ShapeBuffer

/* ---- Real-time tick helper (60 ticks per second, matches original game) ---- */
#ifdef _WIN32
extern "C" __declspec(dllimport) unsigned long long __stdcall GetTickCount64(void);
#endif
inline long Platform_Get_Ticks60(void) {
#ifndef _WIN32
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)(ts.tv_sec * 60 + ts.tv_nsec / 16666667);
#else
    return (long)(GetTickCount64() * 60 / 1000);
#endif
}

/* ---- Timer classes ---- */
class TimerClass {
public:
    TimerClass(unsigned long val = 0, BOOL active = TRUE);
    ~TimerClass() {}
    long Get_Ticks() const { return Elapsed(); }
    long Time() const { return Elapsed(); }
    long Set(long value) { long old = Elapsed(); Started = Platform_Get_Ticks60(); Accumulated = value; Active = TRUE; return old; }
    long Set(long value, bool start) { Set(value); if (!start) Stop(); return value; }
    long Stop() { if (Active) { Accumulated = Elapsed(); Active = FALSE; } return Accumulated; }
    long Start() { if (!Active) { Started = Platform_Get_Ticks60(); Active = TRUE; } return Elapsed(); }
    BOOL Is_Active() const { return Active; }
    operator long() const { return Time(); }
protected:
    long Elapsed() const {
        if (!Active) return Accumulated;
        long now = Platform_Get_Ticks60();
        return Accumulated + (now - Started);
    }
    long Started;
    long Accumulated;
    BOOL Active;
};

class CountDownTimerClass : public TimerClass {
public:
    CountDownTimerClass(unsigned long set = 0, BOOL on = TRUE) : TimerClass(0, on), DelayTime((long)set) { if (set) Set((long)set); }
    ~CountDownTimerClass() {}
    long Set(long value) { DelayTime = value; Started = Platform_Get_Ticks60(); Accumulated = 0; Active = TRUE; return value; }
    long Set(long value, bool start) { Set(value); if (!start) Stop(); return value; }
    long Time() const { long elapsed = TimerClass::Elapsed(); long remain = DelayTime - elapsed; return (remain > 0) ? remain : 0; }
    int  Expired() const { return (Time() == 0); }
    operator long() const { return Time(); }
protected:
    long DelayTime;
};

class WinTimerClass {
public:
    WinTimerClass(unsigned = 60, BOOL = FALSE) {}
    long Get_System_Tick_Count(void) { return Platform_Get_Ticks60(); }
    long Get_User_Tick_Count(void) { return Platform_Get_Ticks60(); }
};

class TickCountClass {
public:
    long Time() const { return Platform_Get_Ticks60(); }
    operator long() const { return Platform_Get_Ticks60(); }
    TickCountClass& operator=(long v) { (void)v; return *this; }
};
extern TickCountClass TickCount;

/* ---- Sound/Audio ---- */
int  Play_Sample(void const* sample, int priority = 0, int volume = 255, signed short panloc = 0);
int  File_Stream_Sample_Vol(char const* filename, int volume, int handle = 0);
void Fade_Sample(int handle, int ticks);
int  Sample_Status(int handle);
void Stop_Sample(int handle);
void Stop_Sample_Playing(void const* sample);
int  Is_Sample_Playing(void const* sample);
void* Load_Sample(char const* filename);
void  Free_Sample(void const* sample);
void Sound_Callback(void);
extern int StreamLowImpact;
void Fade_Palette_To(void const* palette, int delay, void (*callback)(void) = nullptr);
void Shake_Screen(int shakes);
void Platform_Show_Keyboard(bool show);
extern bool g_touch_gameplay_active;

/* ---- Animation ---- */
void* Open_Animation(char const* filename, char* buffer, long size, int flags, void* palette = 0);
void  Close_Animation(void* handle);
unsigned long Animate_Frame(void* handle, GraphicViewPortClass& view, int frame);
int   Get_Animation_Frame_Count(void* handle);

#ifndef WSA_OPEN_FROM_MEM
#define WSA_OPEN_FROM_MEM  0x0000
#define WSA_OPEN_TO_PAGE   0x0001
#define WSA_OPEN_DIRECT    0x0002
#define WSA_OPEN_FROM_DISK 0x0004
typedef int WSAOpenType;
#endif

#define VQAMODE_RUN 0
inline void Set_Primary_Buffer_Format(void) {}

/* Buffer pixel access (mapsel.cpp) */
void Buffer_Put_Pixel(GraphicBufferClass& buf, int x, int y, unsigned char color);
unsigned char Buffer_Get_Pixel(GraphicBufferClass& buf, int x, int y);

/* ---- Network function stubs (to be replaced by TCP/IP later) ---- */
void Shutdown_Network(void);
void Destroy_Connection(int id, int error);
int Process_Global_Packet(void* packet, void* address);
unsigned long Compute_Name_CRC(char* name);
bool Init_Network(void);
bool Remote_Connect(void);
int Select_Serial_Dialog(void);
int Com_Scenario_Dialog(void);
int Com_Show_Scenario_Dialog(void);
bool Server_Remote_Connect(void);
int Com_Fake_Scenario_Dialog(void);
void Destroy_Null_Connection(int, int);
void Net_Reconnect_Dialog(int, int, int, unsigned long);
int Reconnect_Modem(void);
void Shutdown_Modem(void);

/* IPX address types */
typedef unsigned char NetNodeType[6];
typedef unsigned char NetNumType[4];
void Check_For_Focus_Loss(void);
void Register_Game_End_Time(void);
void Register_Game_Start_Time(void);
void Send_Statistics_Packet(void);
extern bool GameStatisticsPacketSent;
extern bool ConnectionLost;
extern void* PacketLater;
extern bool NetOpen;

/* ---- VQA command constants ---- */
#define VQACMD_READ   1
#define VQACMD_WRITE  2
#define VQACMD_SEEK   3
#define VQACMD_OPEN   4
#define VQACMD_CLOSE  5
#define VQACMD_INIT   6
#define VQACMD_CLEANUP 7

/* KN directional keys for numpad */
#define KN_UPLEFT     199
#define KN_UPRIGHT    201
#define KN_DOWNLEFT   207
#define KN_DOWNRIGHT   209
#define KN_CENTER     76

/* CCMessageBox is defined in msgbox.h */

/* ---- Win32 File API stubs ---- */
#define GENERIC_READ        0x80000000
#define FILE_SHARE_READ     0x00000001
#define OPEN_EXISTING       3
#define FILE_ATTRIBUTE_NORMAL 0x80
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
inline HANDLE CreateFile(const char*, DWORD, DWORD, void*, DWORD, DWORD, void*) { return INVALID_HANDLE_VALUE; }
inline BOOL CloseHandle(HANDLE) { return TRUE; }
inline DWORD GetLastError(void) { return 0; }
inline BOOL GetVolumeInformation(const char*, char*, int, DWORD*, DWORD*, DWORD*, char*, int) { return FALSE; }

/* DirectSound stubs */
typedef void* LPDIRECTSOUND;
typedef void* LPDIRECTSOUNDBUFFER;
extern LPDIRECTSOUND SoundObject;
extern LPDIRECTSOUNDBUFFER PrimaryBufferPtr;

/* Win32 cursor */
inline int ShowCursor(int show) { (void)show; return 0; }

/* C runtime stubs */
inline void randomize(void) { srand(0); }
inline char* strrev(char* s) {
    if (!s) return s;
    int len = strlen(s);
    for (int i = 0; i < len/2; i++) {
        char t = s[i]; s[i] = s[len-1-i]; s[len-1-i] = t;
    }
    return s;
}

/* Memory type */
#define MEM_REAL 0

/* GetCDClass additional method */

/* DOS disk functions */
#ifndef _WIN32
struct diskfree_t {
    unsigned total_clusters;
    unsigned avail_clusters;
    unsigned sectors_per_cluster;
    unsigned bytes_per_sector;
};
inline int _dos_getdiskfree(int, struct diskfree_t* d) {
    if(d) { d->total_clusters=1000000; d->avail_clusters=500000; d->sectors_per_cluster=8; d->bytes_per_sector=512; }
    return 0;
}
#else
/* MinGW provides _diskfree_t/_getdiskfree in <direct.h>; forward-declare here
 * to avoid pulling in the full windows.h header chain at this point. */
struct _diskfree_t;
#define diskfree_t _diskfree_t
extern "C" unsigned __cdecl _getdiskfree(unsigned, struct _diskfree_t*);
inline int _dos_getdiskfree(unsigned drv, _diskfree_t* d) { return (int)_getdiskfree(drv, d); }
#endif
inline void _dos_getdrive(unsigned* d) { if(d) *d = 3; }

/* GetCDClass additional methods */

/* ---- VQA player (implemented in vqa.src/vqa_decoder.cpp) ---- */
#include "vqa_decoder.h"

#define VQACFGF_TOPLEFT  0x0001
#define VQACFGF_NOSKIP   0x0004
#define VQAOPTF_CAPTIONS 0x0010
#define VQAOPTF_EVA      0x0020
#define VQAOPTF_MONO     0x0040
#define VQAOPTF_SLOWPAL  0x0080
inline void VQA_DefaultConfig(VQAConfig* c) { if(c) memset(c, 0, sizeof(*c)); }
inline VQAConfig* VQA_Configure(VQAHandle*) { return nullptr; }

/* ---- DDE stub ---- */
typedef void* HCONV;
typedef void* HDDEDATA;
typedef void* HSZ;
class DDEServerClass {
public:
    enum { DDE_PACKET_GAME_RESULTS = 0 };
    int IsOpen() { return 0; }
    int Time_Since_Heartbeat() { return 0; }
    void Disable() {}
    void Enable() {}
    int Get_MPlayer_Game_Info() { return 0; }
    char* Get_MPlayer_Registry_Key() { return (char*)""; }
};

/* ---- GetCDClass stub ---- */
class GetCDClass {
public:
    int GetCDDrive(void) { return 0; }
    int Get_First_CD_Drive(void) { return 0; }
    int Get_Number_Of_Drives(void) { return 0; }
    int Get_Next_CD_Drive(void) { return 0; }
};

/* ---- Compression ---- */
int  LCW_Uncomp(void const* source, void* dest, unsigned long length);
unsigned long LCW_Uncompress(void const* source, void* dest, unsigned long length, unsigned long dest_max = 0);
void Apply_XOR_Delta(void* dst, void const* src);
void Apply_XOR_Delta_To_Page_Or_Viewport(void* dst, void const* src, int width, int nextrow, int copy);
void CCDebugString(const char* str);
unsigned long LCW_Comp(void const* source, void* dest, unsigned long length);

/* ---- Fading / palette tables ---- */
void* Build_Fading_Table(void const* palette, void* dest, int color, int frac);
void* Make_Palette_Table(void const* palette);

/* ---- CRC ---- */
long Calculate_CRC(void const* buffer, long length);

/* ---- Miscellaneous ---- */
unsigned Random(void);
int  IRandom(int minv, int maxv);
int  Desired_Facing256(int srcx, int srcy, int dstx, int dsty);
int  Desired_Facing8(int srcx, int srcy, int dstx, int dsty);
char const* Extract_String(void const* data, int index);
void Delay(int ticks);
void* Add_Long_To_Pointer(void const* ptr, long offset);
void  Buffer_To_Page(int x, int y, int w, int h, void* buffer, GraphicViewPortClass& page);
int   Extract_Shape_Count(void const* buffer);
int   Confine_Rect(int* x, int* y, int w, int h, int xmax, int ymax);
void  Prog_End(char const* why = nullptr, int fatal = 0);
void  Register_Icon_Set(void* iconset, BOOL pre_loaded = FALSE);
void* Get_Icon_Set_Map(void* iconset);
void  Invalidate_Cached_Icons(void);
void  Set_Window(int window, int x, int y, int w, int h);
void  Change_Window(int window);
int   IsBadReadPtr(void const* lp, unsigned int ucb);
int   Reverse_Long(int value);
int   Swap_Long(int value);
BOOL  Set_Video_Mode(HWND hwnd, int w, int h, int bits);
void  Reset_Video_Mode(void);
inline DWORD GetTickCount(void) { return 0; }
inline void Sleep(DWORD ms) { (void)ms; }

extern void* OverlappedVideoBlits;

/* ---- Window list ---- */
#ifndef WINDOWX
#define WINDOWX 0
#define WINDOWY 1
#define WINDOWWIDTH 2
#define WINDOWHEIGHT 3
#endif
extern int WindowList[][8];
extern int WindowCount;

/* ---- Screen constants ---- */
#ifndef DEFAULT_SCREEN_WIDTH
#define DEFAULT_SCREEN_WIDTH  320
#define DEFAULT_SCREEN_HEIGHT 200
#endif

/* ---- Buffer types ---- */
enum MemoryFlagType { MEM_NORMAL = 0, MEM_NEW = 1, MEM_CLEAR = 2 };
#ifndef BT_SYSTEM
#define BT_SYSTEM  0
#define BT_VIDMEM  1
#endif

/* GBC_Enum defined earlier */

/* ---- AllSurfaces stub ---- */
struct AllSurfacesClass { int SurfacesRestored; };
extern AllSurfacesClass AllSurfaces;

/* ---- Monochrome debug stubs ---- */
class MonoClass {
public:
    enum { MAX_MONO_PAGES = 16 };
    enum BoxStyleType { SINGLE, DOUBLE_HORZ, DOUBLE_VERT, DOUBLE, COUNT };
    MonoClass() {}
    static void Enable(void) {}
    static void Disable(void) {}
    static int Is_Enabled(void) { return 0; }
    static MonoClass* Get_Current(void) { return nullptr; }
    void Clear() {}
    void Print(char const*) {}
    void Printf(char const*, ...) {}
    void Text_Print(char const*, int, int, char = 2) {}
    void View() {}
    void Set_Cursor(int, int) {}
    void Set_Default_Attribute(char) {}
    void Draw_Box(int, int, int, int, char = 2, BoxStyleType = SINGLE) {}
};

/* Memory info functions */
inline long Heap_Size(int = 0) { return 64*1024*1024; }
inline long Ram_Free(int = 0) { return 32*1024*1024; }
inline long Total_Ram_Free(int = 0) { return 32*1024*1024; }

void Mono_Set_Cursor(int x, int y);
int  Mono_Printf(char const *string, ...);
void Mono_Clear_Screen(void);
void Mono_Text_Print(void const *text, int x, int y, int attrib);
void Mono_Draw_Rect(int x, int y, int w, int h, int attrib, int thick);
void Mono_Print(void const *text);

/* ---- Portable JSHELL.H helpers (replacing #pragma aux) ---- */
void Set_Bit(void* array, int bit, int value);
int  Get_Bit(void const* array, int bit);
int  First_True_Bit(void const* array, int max_bit = 0x7FFFFFFF);
int  First_False_Bit(void const* array, int max_bit = 0x7FFFFFFF);
int  Bound(int original, int mn, int mx);
unsigned Fixed_To_Cardinal(unsigned base, unsigned fixed);
unsigned Cardinal_To_Fixed(unsigned base, unsigned cardinal);

/* ---- Stuff_Key_Num ---- */
void Stuff_Key_Num(int key);

/* ---- Networking stubs (IPX/serial removed — TCP/IP to be rebuilt later) ---- */
class IPXAddressClass {
public:
    IPXAddressClass() { memset(this, 0, sizeof(*this)); }
    IPXAddressClass(void const* net, void const* node) { Set_Address(net, node); }
    bool operator==(IPXAddressClass const&) const { return false; }
    bool operator!=(IPXAddressClass const&) const { return true; }
    bool Is_Broadcast() const { return false; }
    void Get_Address(void*, void*) const {}
    void Set_Address(void const*, void const*) {}
private:
    unsigned char Network[4];
    unsigned char Node[6];
};

class IPXManagerClass;
class NullModemClass;

/* NodeNameType is defined in session.h / function.h */

/* Connection manager stubs */
class ConnManClass {
public:
    virtual ~ConnManClass() {}
    virtual int Num_Connections() { return 0; }
    virtual int Connection_ID(int) { return 0; }
    virtual int Connection_Index(int) { return 0; }
    virtual void Service() {}
    virtual int Send_Private_Message(void*, int, int=0, int=0) { return 0; }
    virtual int Get_Private_Message(void*, int*, int*, int* =0) { return 0; }
    virtual int Private_Num_Send(int=0) { return 0; }
    virtual int Private_Num_Receive(int=0) { return 0; }
    virtual int Response_Time() { return 0; }
    virtual void Reset_Response_Time() {}
    virtual void Set_Timing(int, int, int) {}
    virtual void Configure_Debug(int, int, int, char** =0, int* =0) {}
    virtual void Mono_Debug_Print(int=0, int=0) {}
    enum { CONNECTION_NONE = -1 };
};
class NullModemConnManClass { public: int Num_Connections() { return 0; } };

/* CommHeaderType used in session.h/queue.h */
typedef struct {
    unsigned short MagicNumber;
    unsigned char Code;
    unsigned long PacketID;
} CommHeaderType;

/* COORD type alias */
typedef unsigned long COORD;

/* NullModemClass stub */
class NullModemClass : public ConnManClass {
public:
    NullModemClass(int a=0, ...) { (void)a; }
    int Num_Connections() { return 0; }
    void Shutdown() {}
    void Service() {}
    int Send_Message(void*, int, int=0) { return 0; }
    int Get_Message(void*, int*, int*) { return 0; }
    void Init_Send_Queue() {}
    int Response_Time() { return 0; }
    int Get_Message(void*, int*) { return 0; }
    void* BuildBuf;
    int MaxLen;
};

/* IPXManagerClass stub */
class IPXGlobalConnClass {
public:
    enum { COMMAND_AND_CONQUER = 0 };
};
#define VIRGIN_SOCKET 0x4CC7
class IPXManagerClass : public ConnManClass {
public:
    IPXManagerClass(int glb_maxlen, int pvt_maxlen, int glb_num_packets,
                    int pvt_num_packets, unsigned short socket,
                    unsigned short product_id) {
        (void)glb_maxlen; (void)pvt_maxlen; (void)glb_num_packets;
        (void)pvt_num_packets; (void)socket; (void)product_id;
    }
    int Num_Connections() { return 0; }
    int Connection_ID(int) { return 0; }
    void Delete_Connection(int) {}
    int Is_IPX() { return 0; }
    void Set_Bridge(void*) {}
    int Send_Global_Message(void*, int, int=0, void* =0) { return 0; }
    int Get_Global_Message(void*, int*, IPXAddressClass*, unsigned short* =0) { return 0; }
    int Global_Num_Send() { return 0; }
    int Global_Num_Receive() { return 0; }
    int Private_Num_Send(int=0) { return 0; }
    int Private_Num_Receive(int=0) { return 0; }
    int Send_Private_Message(void*, int, int=0, int=0) { return 0; }
    int Get_Private_Message(void*, int*, int*, int* =0) { return 0; }
    int Create_Connection(int, char*, void*) { return 0; }
    void Service() {}
    char* Connection_Name(int) { return (char*)""; }
    IPXAddressClass* Connection_Address(int) { static IPXAddressClass a; return &a; }
    int Connection_Index(int) { return 0; }
    void Set_Socket(unsigned short) {}
};

/* GameType and SerialSettingsType are defined in session.h / defines.h */

/* ---- _Kbd alias ---- */
extern WWKeyboardClass* _Kbd;

/* ---- Additional stubs found during expanded compilation ---- */
void Conditional_Hide_Mouse(int x1, int y1, int x2, int y2);
void Conditional_Show_Mouse(void);
/* Memory_Error is a function pointer, not a function */
typedef void (*MemoryErrorHandlerType)(void);
extern MemoryErrorHandlerType Memory_Error;
void Memory_Error_Handler(void);
void* Resize_Alloc(void* ptr, unsigned long size);
int memicmp(void const* s1, void const* s2, size_t n);

/* SoundType is a global variable (int), not a typedef */
extern int SoundType;
void Set_Score_Vol(int volume);

/* TickCount should be a class with .Time() method in some contexts */

/* htonl/ntohl */
#ifndef _WIN32
#include <arpa/inet.h>
#else
#include <cstdint>
static inline uint32_t htonl(uint32_t x) { return __builtin_bswap32(x); }
static inline uint32_t ntohl(uint32_t x) { return __builtin_bswap32(x); }
static inline uint16_t htons(uint16_t x) { return __builtin_bswap16(x); }
static inline uint16_t ntohs(uint16_t x) { return __builtin_bswap16(x); }
#endif

/* LoadLibrary stub */
inline void* LoadLibrary(const char*) { return nullptr; }
inline void* GetProcAddress(void*, const char*) { return nullptr; }
inline void FreeLibrary(void*) {}

/* TickCountClass defined earlier in this file */

/* ---- Missing type/function declarations ---- */
extern int FontYSpacing;
extern void* FontPtr;

typedef struct {
    void* Data;
    int Size;
    int SampleRate;
    int BitsPerSample;
    int Channels;
} SampleDataType;

/* SampleType is a global int variable (audio hardware type), not a struct */
extern int SampleType;
#define SAMPLE_NONE 0

/* Icon set header — exactly 32 bytes, matching the on-disk format.
 * Icons and Map are int32 offsets from the start of the struct.
 * Use IControl_Icons() / IControl_Map() helpers to resolve to pointers. */
#pragma pack(push, 1)
typedef struct {
    int16_t  Width;
    int16_t  Height;
    int16_t  Count;
    int16_t  Allocated;
    int32_t  Size;
    int32_t  Icons;
    int32_t  Palettes;
    int32_t  Remaps;
    int32_t  TransFlag;
    int32_t  Map;
} IControl_Type;
#pragma pack(pop)

inline unsigned char* IControl_Icons(void const* iset) {
    IControl_Type const* ic = (IControl_Type const*)iset;
    return ic->Icons ? (unsigned char*)iset + ic->Icons : nullptr;
}
inline unsigned char* IControl_Map(void const* iset) {
    IControl_Type const* ic = (IControl_Type const*)iset;
    return ic->Map ? (unsigned char*)iset + ic->Map : nullptr;
}

void Set_Shape_Buffer(void* buffer, long size);
void Write_PCX_File(char const* name, GraphicViewPortClass& viewport, unsigned char* palette);
extern unsigned char CurrentPalette[];

/* Window drawing */
void Window_Box(int window, int style);
extern int Window;  /* current active window */

/* ---- Additional missing declarations (expansion pass 2) ---- */
void* Extract_Shape(void const* buffer, int shape);
int Get_Shape_Width(void const* shape);
int Get_Shape_Height(void const* shape);
int Get_Shape_Uncomp_Size(void const* shape);
int Get_Shape_Original_Height(void const* shape);
void Convert_RGB_To_HSV(unsigned r, unsigned g, unsigned b, unsigned* h, unsigned* s, unsigned* v);
void Convert_HSV_To_RGB(unsigned h, unsigned s, unsigned v, unsigned* r, unsigned* g, unsigned* b);
int Get_Digi_Handle(void);
void Set_Score_Volume(int volume);

/*
 * PTR_TO_INT / PTR_TO_ENUM — portable pointer-to-integer casts for save/load
 * serialization. The original 32-bit code stored pointer values as small ints.
 */
#define PTR_TO_INT(type, ptr) ((type)(intptr_t)(ptr))

/* CompHeaderType for JSHELL.CPP Load_Uncompress.
** On-disk format: [Method:1][pad:1][Size:4][Skip:2] = 8 bytes.
** Must be packed and use fixed-width types for LP64 correctness. */
#pragma pack(push, 1)
typedef struct {
    uint8_t  Method;   /* Compression method: 0=none, 3=RLE, 4=LCW */
    uint8_t  pad;
    uint32_t Size;     /* Uncompressed data size */
    uint16_t Skip;     /* Bytes to skip (usually 768 = palette) */
} CompHeaderType;
#pragma pack(pop)

/* WWKEY_VK_BIT used for keyboard masking */
#ifndef WWKEY_VK_BIT
#define WWKEY_VK_BIT 0x1000
#endif

/* hfile type used by temp.cpp (Win32 file handle) */
typedef int hfile;

/* Raw file stubs that reference Handle */
#define INVALID_FILE_HANDLE -1

/* DirectDraw / video stubs */
inline void Wait_Blit(void) {}
inline void Wait_Vert_Blank(void) {}

/* Win32 file functions used by some files */
#define OF_READ 0
#define OF_SHARE_DENY_WRITE 0
#define OF_SHARE_EXCLUSIVE 0
inline int _lopen(const char*, int) { return -1; }
inline int _lcreat(const char*, int) { return -1; }
inline void _lclose(int) {}
inline int _lread(int, void*, int) { return 0; }
inline int _lwrite(int, const void*, int) { return 0; }

/* VQA init (used by intro.cpp) */
inline void VQA_Init(VQAHandle*, void*) {}

/* MEMORYSTATUS (used by intro.cpp) */
typedef struct { unsigned long dwLength; unsigned long dwTotalPhys; unsigned long dwAvailPhys; } MEMORYSTATUS;
inline void GlobalMemoryStatus(MEMORYSTATUS* ms) { if(ms) { ms->dwTotalPhys = 64*1024*1024; ms->dwAvailPhys = 32*1024*1024; } }

/* WW_ERROR for ccfile.cpp */
#ifndef WW_ERROR
#define WW_ERROR -1
#endif

/* Icon cache counters (display.cpp) */
extern int CachedIconsDrawn;
extern int UnCachedIconsDrawn;
int Clip_Rect(int* x, int* y, int* dw, int* dh, int width, int height);

/* ---- DOS file search stubs (for loaddlg.cpp save game enumeration) ---- */
struct find_t {
    char reserved[21];
    char attrib;
    unsigned short wr_time;
    unsigned short wr_date;
    unsigned long  size;
    char name[260];
    /* POSIX find state */
    void* _dir = nullptr;
    char _pattern[260] = {};
    char _dirpath[260] = {};
};

#define _A_NORMAL 0x00
#define _A_SUBDIR 0x10

#include <dirent.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <fnmatch.h>
#else
/* Minimal fnmatch polyfill for MinGW (no fnmatch.h on Windows).
 * Handles * and ? wildcards; always case-insensitive (game uses uppercase names). */
#include <cctype>
#define FNM_CASEFOLD 0
static inline int fnmatch(const char* pat, const char* str, int /*flags*/)
{
    if (*pat == '\0') return *str ? -1 : 0;
    if (*pat == '*') {
        while (*(pat+1) == '*') pat++;
        if (!*(pat+1)) return 0;
        for (; *str; str++)
            if (fnmatch(pat+1, str, 0) == 0) return 0;
        return -1;
    }
    if (*str == '\0') return -1;
    if (*pat != '?' && tolower((unsigned char)*pat) != tolower((unsigned char)*str)) return -1;
    return fnmatch(pat+1, str+1, 0);
}
#endif

/* DOS file-find emulation using POSIX opendir/readdir.
 * State is stored in the find_t struct itself to support multiple concurrent finds. */

inline int _dos_findnext(struct find_t* ff);  /* forward decl */

inline int _dos_findfirst(const char* path, unsigned attr, struct find_t* ff) {
    (void)attr;
    /* Close any previous find on this struct */
    if (ff->_dir) { closedir((DIR*)ff->_dir); ff->_dir = nullptr; }

    /* Extract directory and pattern from path */
    const char* slash = strrchr(path, '/');
    char dirpath[260] = ".";
    const char* pattern = path;
    if (slash) {
        int dlen = (int)(slash - path);
        strncpy(dirpath, path, dlen);
        dirpath[dlen] = 0;
        pattern = slash + 1;
    }
    strncpy(ff->_pattern, pattern, sizeof(ff->_pattern) - 1);
    ff->_pattern[sizeof(ff->_pattern) - 1] = 0;
    strncpy(ff->_dirpath, dirpath, sizeof(ff->_dirpath) - 1);
    ff->_dirpath[sizeof(ff->_dirpath) - 1] = 0;
    ff->_dir = opendir(dirpath);
    if (!ff->_dir) return -1;
    return _dos_findnext(ff);
}

inline int _dos_findnext(struct find_t* ff) {
    if (!ff->_dir) return -1;
    struct dirent* ent;
    while ((ent = readdir((DIR*)ff->_dir)) != nullptr) {
        if (fnmatch(ff->_pattern, ent->d_name, FNM_CASEFOLD) == 0) {
            strncpy(ff->name, ent->d_name, sizeof(ff->name) - 1);
            ff->name[sizeof(ff->name) - 1] = 0;
            /* Get file modification time and convert to DOS format */
            char fullpath[520];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", ff->_dirpath, ent->d_name);
            struct stat st;
            if (stat(fullpath, &st) == 0) {
                struct tm* tm = localtime(&st.st_mtime);
                ff->wr_date = (unsigned short)(((tm->tm_year - 80) << 9) | ((tm->tm_mon + 1) << 5) | tm->tm_mday);
                ff->wr_time = (unsigned short)((tm->tm_hour << 11) | (tm->tm_min << 5) | (tm->tm_sec / 2));
            } else {
                ff->wr_date = 0;
                ff->wr_time = 0;
            }
            return 0;
        }
    }
    closedir((DIR*)ff->_dir);
    ff->_dir = nullptr;
    return -1;
}

/* ---- Expansion pass 3 ---- */
unsigned long Uncompress_Data(void const* src, void* dst);
void Set_Mouse_Cursor(int hotx, int hoty, void const* cursor);
void Modem_Signoff(void);
/* KN_L defined as macro above */

#define VQAOPTF_AUDIO 0x0001
#define VQAOPTF_SLOW  0x0004

class PacketClass {
public:
    void Add_Field(const char*, const char*) {}
    void Add_Field(const char*, int) {}
    void Add_Field(const char*, unsigned int) {}
    void Add_Field(const char*, long) {}
    void Add_Field(const char*, unsigned long) {}
    void Add_Field(const char*, void*, int) {}
    char* Create_Comms_Packet(int&) { return nullptr; }
};

/* Internet server for stats */
inline int Server_Remote_Connect_Send(void*, int) { return 0; }
inline int Server_Remote_Connect_Recv(void*, int, int) { return 0; }
extern int Server;

/* PhoneEntryClass — was in phone.h (modem phonebook) */
class PhoneEntryClass {
public:
    char Name[64];
    char Number[64];
    struct {
        int Port; int IRQ; int Baud;
        char ModemName[64]; char InitString[64]; char CallWaitString[64];
        int CallWaitStringIndex; int Compression; int ErrorCorrection; int HardwareFlowControl;
        int DialMethod; int InitStringIndex;
    } Settings;
};

/* strcmpi alias */
#ifndef strcmpi
#define strcmpi strcasecmp
#endif

/* PacketClass binary field */
inline void Packet_Add_Field_Binary(PacketClass& pkt, const char* name, void* data, int len) {
    (void)pkt; (void)name; (void)data; (void)len;
}

/* DDE_PACKET_GAME_RESULTS defined in DDEServerClass enum */

/* DirectDraw stubs for stats.cpp */
typedef struct { int dwSize; int dwVidMemTotal; int dwVidMemFree; int dwCaps; } DDCAPS;
#define DD_OK 0
inline int DirectDraw_GetCaps(DDCAPS*, DDCAPS*) { return DD_OK; }
struct IDirectDraw { int GetCaps(DDCAPS*, DDCAPS*) { return 0; } };
extern IDirectDraw* DirectDrawObject;
extern DDCAPS video_capabilities;
int Send_Data_To_DDE_Server(void*, int, int);

/* Win32 file time stubs */
typedef struct { unsigned long dwLowDateTime; unsigned long dwHighDateTime; } FILETIME;
inline int GetFileTime(HANDLE, void*, void*, FILETIME*) { return 0; }
inline int GetModuleFileName(void*, char*, int) { return 0; }

/* _last_pos / _last_frame for radar static locals */
