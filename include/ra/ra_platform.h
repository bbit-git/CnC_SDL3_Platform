/*
 * ra_platform.h — Master platform abstraction for the modernized Red Alert engine.
 *
 * Replaces: windows.h, watcom.h, wwlib32.h, dos.h, mem.h, direct.h,
 *           process.h, new.h, vqa32 headers, modem.h, fast.h, commlib.h,
 *           conio.h, i86.h, and all Watcom #pragma aux inline assembly.
 *
 * Provides portable type definitions, function stubs, and class declarations
 * that allow the preserved Red Alert engine code to compile on Linux/Android.
 * Based on td_platform.h (CNC/Tiberian Dawn), adapted for RA.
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
#include <fcntl.h>
#include <unistd.h>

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

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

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

#ifndef VOID
#define VOID void
#endif
#ifndef __cdecl
#define __cdecl
#endif
#ifndef cdecl
#define cdecl __cdecl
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
#ifndef __far
#define __far
#endif
#ifndef far
#define far __far
#endif
#ifndef __int64
#define __int64 long long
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

/* min/max defined below, after all system includes */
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

/* RA keyboard uses Win32 VK codes — types and constants defined in key.h/keyboard.h */

/* Stubs needed by RA engine code */
#define WWDebugString(s) CCDebugString(s)
#define MCGA_MODE 0
inline void Set_Original_Video_Mode(int) {}
inline BOOL Set_Video_Mode(int) { return TRUE; }  /* DOS single-arg overload */

/* Global mouse position variables (used by non-WIN32 KeyboardClass in jshell.h) */
extern int MouseQX;
extern int MouseQY;

/* getch/kbhit provided by compat/conio.h (included via jshell.h → <conio.h>) */

/* itoa — MSVC C runtime function not available on POSIX */
inline char* itoa(int value, char* str, int base) {
    if (base == 10) sprintf(str, "%d", value);
    else if (base == 16) sprintf(str, "%x", value);
    else sprintf(str, "%d", value);
    return str;
}

enum {
    BREAKON = 0x0001,
    SCROLLLOCKON = 0x0002,
    TRACKEXT = 0x0004,
    PAUSEON = 0x0008,
    CTRLSON = 0x0010,
    CTRLCON = 0x0020,
    FILTERONLY = 0x0040,
    TASKSWITCHABLE = 0x0080,
    PASSBREAKS = 0x0100,
    DEBUGINT = 0x0200
};

inline void Keyboard_Attributes_On(int) {}
inline void Keyboard_Attributes_Off(int) {}

/* KA_* constants defined in key.h */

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
    SHAPE_SCALING = 0x0004, SHAPE_BOTTOM = 0x0008, SHAPE_VIEWPORT_REL = 0x0010, SHAPE_WIN_REL = 0x0010,
    SHAPE_CENTER = 0x0020, SHAPE_FADING = 0x0100, SHAPE_PREDATOR = 0x0200,
    SHAPE_COMPACT = 0x0400, SHAPE_PRIORITY = 0x0800, SHAPE_GHOST = 0x1000,
    SHAPE_SHADOW = 0x2000, SHAPE_PARTIAL = 0x4000, SHAPE_COLOR = 0x8000
} ShapeFlags_Type;

enum DirType : unsigned char;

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
#ifndef _stricmp
#define _stricmp strcasecmp
#endif
#ifndef strcmpi
#define strcmpi strcasecmp
#endif
#ifndef strnicmp
#define strnicmp strncasecmp
#endif
#ifndef _strlwr
#define _strlwr strlwr
#endif

char* strupr(char* s);
char* strlwr(char* s);

/* Westwood PRIVATE = static (from wwstd.h) */
#ifndef PRIVATE
#define PRIVATE static
#endif

/* ---- Graphics classes ---- */
enum GBC_Enum { GBC_NONE = 0, GBC_VIDEOMEM = 1, GBC_VISIBLE = 2 };

class GraphicViewPortClass;
class BitmapClass;
class TPoint2D;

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
    void Scale_Rotate(BitmapClass& bmp, TPoint2D const& pt, long scale, unsigned char angle);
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

class VideoBufferClass : public GraphicBufferClass {
public:
    VideoBufferClass() = default;
    long To_Buffer(int, int, int, int, void*) { return 0; }
};

class BufferClass {
public:
    BufferClass(void* buffer = nullptr, long size = 0);
    BufferClass(long size);
    BufferClass(GraphicBufferClass& gb) : Buffer(gb.Get_Buffer()), Size(gb.Get_Size()), IsAllocated(FALSE) {}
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
extern GraphicViewPortClass SeenBuff;
inline void Shadow_Blit(int, int, int, int, GraphicBufferClass& source, GraphicBufferClass& dest, void*)
{
    source.Blit(dest);
}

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

#ifndef RA_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR
#ifdef __ANDROID__
#define RA_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR 3
#define RA_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR 2
#else
#define RA_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR 1
#define RA_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR 1
#endif
#endif

#ifndef RA_DEFAULT_TEXT_BUTTON_BASE_PADDING
#define RA_DEFAULT_TEXT_BUTTON_BASE_PADDING 4
#endif

inline int Default_Text_Button_Height(void)
{
    const int base_height = FontHeight + FontYSpacing + RA_DEFAULT_TEXT_BUTTON_BASE_PADDING;
    return (base_height * RA_DEFAULT_TEXT_BUTTON_HEIGHT_NUMERATOR
        + RA_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR - 1)
        / RA_DEFAULT_TEXT_BUTTON_HEIGHT_DENOMINATOR;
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

/* WWMouseClass — stub for RA (platform layer provides real implementation) */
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
    void Erase_Mouse(GraphicViewPortClass*, int = 0) {}
    void Erase_Mouse(GraphicBufferClass*, int = 0) {}
    void Draw_Mouse(GraphicViewPortClass*) {}
    void Draw_Mouse(GraphicBufferClass*) {}
    void Clear_Cursor_Clip() {}
    void Set_Cursor_Clip() {}
};
extern WWMouseClass* WWMouse;

/* WWKeyboardClass defined in keyboard.h — RA uses its own VK-based keyboard class */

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
extern unsigned char* _ShapeBuffer;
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
extern short StreamLowImpact;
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
BOOL Set_Primary_Buffer_Format(void);

/* Buffer pixel access (mapsel.cpp) */
void Buffer_Put_Pixel(GraphicBufferClass& buf, int x, int y, unsigned char color);
unsigned char Buffer_Get_Pixel(GraphicBufferClass& buf, int x, int y);

/* ---- Network function stubs (to be replaced by TCP/IP later) ---- */
void Shutdown_Network(void);
void Destroy_Connection(int id, int error);
int Process_Global_Packet(void* packet, void* address);
uint32_t Compute_Name_CRC(char* name);
bool Init_Network(void);
bool Remote_Connect(void);
void Destroy_Null_Connection(int, int);
void Net_Reconnect_Dialog(int, int, int, uint32_t);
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

/* KN directional keys defined in key.h */

/* CCMessageBox is defined in msgbox.h */

/* Win32 file time type (needed by File API stubs below and also by GetFileTime later) */
#ifndef _FILETIME_DEFINED
#define _FILETIME_DEFINED
typedef struct { unsigned long dwLowDateTime; unsigned long dwHighDateTime; } FILETIME;
#endif

/* ---- Win32 File API stubs ---- */
#define GENERIC_READ         0x80000000
#define GENERIC_WRITE        0x40000000
#define FILE_SHARE_READ      0x00000001
#define OPEN_EXISTING        3
#define CREATE_ALWAYS        2
#define FILE_ATTRIBUTE_NORMAL    0x80
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_HIDDEN    0x02
#define FILE_ATTRIBUTE_SYSTEM    0x04
#define FILE_ATTRIBUTE_TEMPORARY 0x100
#define FILE_BEGIN           0
#define FILE_CURRENT         1
#define FILE_END             2
#define SEM_FAILCRITICALERRORS 0x0001
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
typedef struct _WIN32_FIND_DATA {
    DWORD dwFileAttributes;
    char cFileName[MAX_PATH];
    char cAlternateFileName[14];
} WIN32_FIND_DATA;
inline HANDLE CreateFile(const char*, DWORD, DWORD, void*, DWORD, DWORD, void*) { return INVALID_HANDLE_VALUE; }
inline HANDLE FindFirstFile(const char*, WIN32_FIND_DATA*) { return INVALID_HANDLE_VALUE; }
inline BOOL FindNextFile(HANDLE, WIN32_FIND_DATA*) { return FALSE; }
inline BOOL FindClose(HANDLE) { return TRUE; }
inline BOOL CloseHandle(HANDLE) { return TRUE; }
inline BOOL ReadFile(HANDLE, void*, DWORD, DWORD*, void*) { return FALSE; }
inline BOOL WriteFile(HANDLE, const void*, DWORD, DWORD*, void*) { return FALSE; }
inline BOOL DeleteFile(const char*) { return FALSE; }
inline DWORD SetFilePointer(HANDLE, LONG, LONG*, DWORD) { return (DWORD)-1; }
inline DWORD GetFileSize(HANDLE, DWORD*) { return 0; }
inline BOOL SetFileTime(HANDLE, const void*, const void*, const void*) { return FALSE; }
inline DWORD SetErrorMode(DWORD) { return 0; }
inline DWORD GetLastError(void) { return 0; }
inline BOOL GetVolumeInformation(const char*, char*, int, DWORD*, DWORD*, DWORD*, char*, int) { return FALSE; }

/* File information stubs */
typedef struct {
    DWORD dwFileAttributes; FILETIME ftCreationTime; FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime; DWORD nFileSizeHigh; DWORD nFileSizeLow;
} BY_HANDLE_FILE_INFORMATION;
inline BOOL GetFileInformationByHandle(HANDLE, BY_HANDLE_FILE_INFORMATION*) { return FALSE; }
inline BOOL FileTimeToDosDateTime(const void*, WORD*, WORD*) { return FALSE; }
inline BOOL DosDateTimeToFileTime(WORD, WORD, void*) { return FALSE; }

/* WinSock stubs (for tcpip.h) — use POSIX socket types on Linux/Android,
 * minimal inline stubs on Windows (multiplayer code is excluded from build). */
#ifndef _WIN32
#include <sys/socket.h>
#include <netinet/in.h>
typedef int SOCKET;
#ifndef INVALID_SOCKET
#define INVALID_SOCKET -1
#endif
#ifndef SOCKET_ERROR
#define SOCKET_ERROR   -1
#endif
#define MAXGETHOSTSTRUCT 1024
typedef struct in_addr IN_ADDR;
typedef struct { char szDescription[257]; char szSystemStatus[129]; } WSADATA;
inline int WSAStartup(unsigned short, WSADATA*) { return -1; }
inline int WSACleanup(void) { return 0; }
inline int WSAGetLastError(void) { return -1; }
#else
/* Minimal stubs — avoid pulling in winsock2.h before windows base types */
#include <cstdint>
typedef uintptr_t SOCKET;
#ifndef INVALID_SOCKET
#define INVALID_SOCKET ((SOCKET)(~0ULL))
#endif
#ifndef SOCKET_ERROR
#define SOCKET_ERROR -1
#endif
#define MAXGETHOSTSTRUCT 1024
struct in_addr { uint32_t s_addr; };
typedef struct in_addr IN_ADDR;
typedef struct { char szDescription[257]; char szSystemStatus[129]; } WSADATA;
inline int WSAStartup(unsigned short, WSADATA*) { return -1; }
inline int WSACleanup(void) { return 0; }
inline int WSAGetLastError(void) { return -1; }
#endif

/* DirectSound stubs */
typedef void* LPDIRECTSOUND;
typedef void* LPDIRECTSOUNDBUFFER;
extern LPDIRECTSOUND SoundObject;
extern LPDIRECTSOUNDBUFFER PrimaryBufferPtr;

/* Win32 cursor */
inline int ShowCursor(int show) { (void)show; return 0; }

/* C runtime stubs */
inline void randomize(void) { srand(0); }
typedef int (*harderr_handler_type)(unsigned, unsigned, unsigned*);
inline void _harderr(harderr_handler_type) {}
inline void Install_Page_Fault_Handle(void) {}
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
inline void _dos_getdrive(unsigned* d) { if(d) *d = 3; }
inline void _dos_setdrive(unsigned, unsigned*) {}

/* DOS file I/O stubs for rawfile.cpp */
inline int _dos_creat(const char*, unsigned, int* handle) { if(handle) *handle = -1; return -1; }
inline int _dos_read(int, void*, unsigned, unsigned* bytes) { if(bytes) *bytes = 0; return -1; }
inline int _dos_write(int, const void*, unsigned, unsigned* bytes) { if(bytes) *bytes = 0; return -1; }
inline int _dos_getftime(int, unsigned*, unsigned*) { return -1; }
inline int _dos_setftime(int, unsigned, unsigned) { return -1; }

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

/* ---- DDE types (class defined in RA's ccdde.h) ---- */
typedef void* HCONV;
typedef void* HDDEDATA;
typedef void* HSZ;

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
/* RA engine code uses 3-param version (lcwuncmp.cpp: 3rd arg is dummy, no source bounds) */
/* lcwuncmp.cpp compiles to C linkage — match it with extern "C" to avoid mangling mismatch */
extern "C" unsigned long LCW_Uncompress(void* source, void* dest, unsigned long length);
/* Platform layer uses 4-param C++ overload (compress.cpp: 3rd=source_len, 4th=dest_max) */
unsigned long LCW_Uncompress(void const* source, void* dest, unsigned long source_len, unsigned long dest_max);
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
/* Desired_Facing256/8 declared in face.h as DirType — shared lib returns int (compatible) */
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
inline unsigned long _lrotl(unsigned long value, int shift)
{
    uint32_t const bits = static_cast<uint32_t>(value);
    unsigned int const amount = static_cast<unsigned int>(shift) & 31U;
    return static_cast<unsigned long>((bits << amount) | (bits >> ((32U - amount) & 31U)));
}

extern void* OverlappedVideoBlits;

/* ---- Window list ---- */
#ifndef WINDOWX
#define WINDOWX 0
#define WINDOWY 1
#define WINDOWWIDTH 2
#define WINDOWHEIGHT 3
#endif
extern int WindowList[][9];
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

class MonoClass;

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

typedef unsigned long COORD;

/* _Kbd declared in keyboard.h — forward-declared here for platform layer use */
class WWKeyboardClass;
extern WWKeyboardClass * _Kbd;

/* ---- Additional stubs found during expanded compilation ---- */
void Conditional_Hide_Mouse(int x1, int y1, int x2, int y2);
void Conditional_Show_Mouse(void);
inline void Window_Hide_Mouse(int) {}
inline void Window_Show_Mouse(void) {}
/* Memory_Error is a function pointer, not a function */
typedef void (*MemoryErrorHandlerType)(void);
extern MemoryErrorHandlerType Memory_Error;
void Memory_Error_Handler(void);
void* Resize_Alloc(void* ptr, unsigned long size);
int memicmp(void const* s1, void const* s2, size_t n);

typedef enum {
    SAMPLE_NONE,
    SAMPLE_SB,
    SAMPLE_SBPRO,
    SAMPLE_PAS,
    SAMPLE_ADLIBG,
    SAMPLE_TANDY,
    SAMPLE_PCSPKR,
    SAMPLE_ADLIB,
    SAMPLE_TEMP = 0x1000,
    SAMPLE_LAST
} Sample_Type;

typedef enum {
    SFX_NONE,
    SFX_ALFX,
    SFX_WWPCSPKR,
    SFX_WWTANDY,
    SFX_PCSPKR,
    SFX_TANDY,
    SFX_MT32,
    SFX_CANVAS,
    SFX_ADLIB,
    SFX_ADLIBG,
    SFX_PASFM,
    SFX_SBFM,
    SFX_SBP1FM,
    SFX_SBP2FM,
    SFX_TEMP = 0x1000,
    SFX_LAST
} SFX_Type;

extern SFX_Type SoundType;
int Set_Score_Vol(int volume);

/* TickCount should be a class with .Time() method in some contexts */

/* htonl/ntohl */
#ifndef _WIN32
#include <arpa/inet.h>
#else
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

extern Sample_Type SampleType;

void Set_Shape_Buffer(void* buffer, long size);
void Write_PCX_File(char const* name, GraphicViewPortClass& viewport, unsigned char* palette);
extern "C" unsigned char CurrentPalette[];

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

/* WWKEY_VK_BIT defined in key.h */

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

/* VQA_Init — real implementation in vqa_decoder.cpp (declared via vqa_decoder.h) */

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
#define _A_VOLID  0x08
#ifndef SH_DENYNO
#define SH_DENYNO 0
#endif
#ifndef SH_DENYWR
#define SH_DENYWR 0
#endif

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

inline int _dos_open(const char* path, int oflags, int* handle) {
    int fd = ::open(path, oflags, 0666);
    if (fd < 0) return errno ? errno : -1;
    if (handle) *handle = fd;
    return 0;
}

inline int _dos_close(int handle) {
    return ::close(handle) == 0 ? 0 : (errno ? errno : -1);
}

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
/* Server declared in RA tcpip.h as bool */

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

/* Win32 file time stubs (FILETIME defined above) */
inline int GetFileTime(HANDLE, void*, void*, FILETIME*) { return 0; }
inline void GetSystemTimeAsFileTime(FILETIME* ft) {
    if (ft) {
        ft->dwLowDateTime = (unsigned long)Platform_Get_Ticks60();
        ft->dwHighDateTime = 0;
    }
}
inline int GetModuleFileName(void*, char*, int) { return 0; }

/* Win32 window management stubs */
extern HWND MainWindow;
inline int SetForegroundWindow(HWND) { return 1; }
inline int ShowWindow(HWND, int) { return 1; }
#define SW_SHOWMAXIMIZED 3

/* Win32 SystemTime */
typedef struct { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
inline void GetSystemTime(SYSTEMTIME* t) {
    if (t) {
        time_t now = time(nullptr);
        struct tm* gm = gmtime(&now);
        t->wYear = gm->tm_year + 1900; t->wMonth = gm->tm_mon + 1;
        t->wDay = gm->tm_mday; t->wHour = gm->tm_hour;
        t->wMinute = gm->tm_min; t->wSecond = gm->tm_sec;
        t->wDayOfWeek = gm->tm_wday; t->wMilliseconds = 0;
    }
}

/* Win32 Registry stubs */
typedef void* HKEY;
#define HKEY_LOCAL_MACHINE ((HKEY)(long)0x80000002)
#define KEY_READ 0x20019
#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS 0
#endif
#ifndef REG_SZ
#define REG_SZ 1
#endif
inline long RegOpenKeyEx(HKEY, const char*, DWORD, DWORD, HKEY*) { return 1; /* fail */ }
inline long RegQueryValueEx(HKEY, const char*, DWORD*, DWORD*, unsigned char*, DWORD*) { return 1; }
inline long RegCloseKey(HKEY) { return 0; }

/* _last_pos / _last_frame for radar static locals */

/* ---- RA-specific stubs ---- */

/* DLL save/load not used in standalone build */
inline bool DLLSave(void*) { return false; }
inline bool DLLLoad(void*) { return false; }

/* MCGA buffer operations */
#define MCGA_Buffer_To_Page(x,y,w,h,buf,page) Buffer_To_Page(x,y,w,h,buf,page)

/* RA uses GraphicBufferClass::To_Buffer — add to BufferClass */
/* (handled via cast in the engine code) */

/* Video mode stubs */
#ifndef MCGA_MODE
#define MCGA_MODE 0
#endif
#define RESET_MODE 0

/* Audio constants */
#define PLAYBACK_RATE_NORMAL 22050

/* Hardware stubs */
inline int Get_CPU(void) { return 6; }  /* Pentium Pro */
inline void Install_Keyboard_Interrupt(void*, int) {}
inline void Remove_Keyboard_Interrupt(void) {}
inline void* Get_RM_Keyboard_Address(void) { return nullptr; }
inline int Get_RM_Keyboard_Size(void) { return 0; }
inline int Install_Mouse(int, int, int, int) { return 1; }
inline void Remove_Mouse(void) {}
inline void Memory_Error_Exit(const char*) {}

/* DLL entry point constants */
#define DLL_PROCESS_ATTACH 1
#define DLL_PROCESS_DETACH 0
#define DLL_THREAD_ATTACH  2
#define DLL_THREAD_DETACH  3

/* Timer stubs */
inline BOOL Remove_Timer_System(void) { return TRUE; }

/* WWDebugString alias */
#define WWDebugString(s) CCDebugString(s)

/* session.cpp DOS guard — we're not DOS */
#ifndef WIN32
#define WIN32
#endif

/* itoa already defined above */

/* FontWidth used by menus.cpp */
extern int FontWidth;

/* Menu helper functions (stubs for WIN32LIB menu system) */
inline int WinX(void) { return 0; }
inline int WinY(void) { return 0; }
inline int Select_To_Entry(int, int, int, int) { return 0; }
/* Coordinates_In_Region is defined as PRIVATE (static) in menus.cpp — no extern declaration needed */
inline void Flash_Line(const char*, int, int, int) {}

/* KN_MMOUSE — not in RA's key.h, define for platform layer compatibility */
#ifndef KN_MMOUSE
#define KN_MMOUSE 0x04
#endif

/* MenuUpdate / MenuSkip are PRIVATE (static) vars in menus.cpp */

/* ---- min/max macros ----
 * Must be defined AFTER all system includes, because <cmath> → <algorithm>
 * can #undef min/max or define std::min/std::max which shadows macros. */
#undef min
#undef max
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define max(a,b) (((a) > (b)) ? (a) : (b))
