/* Minimal <ddraw.h> compatibility surface for preserved RA sources. */
#pragma once

#if __has_include("ra_platform.h")
#include "ra_platform.h"
#elif __has_include("td_platform.h")
#include "td_platform.h"
#else
#error "ddraw.h compat stub requires ra_platform.h or td_platform.h in the include path"
#endif

#ifndef FAILED
#define FAILED(hr) ((hr) < 0)
#endif

#ifndef SUCCEEDED
#define SUCCEEDED(hr) ((hr) >= 0)
#endif

typedef struct tagPALETTEENTRY {
    BYTE peRed;
    BYTE peGreen;
    BYTE peBlue;
    BYTE peFlags;
} PALETTEENTRY, *LPPALETTEENTRY;

typedef struct tagLOGPALETTE {
    WORD palVersion;
    WORD palNumEntries;
    PALETTEENTRY palPalEntry[1];
} LOGPALETTE, *LPLOGPALETTE;

typedef struct tagDDSCAPS {
    DWORD dwCaps;
} DDSCAPS;

typedef struct tagDDSURFACEDESC {
    DWORD dwSize;
    DDSCAPS ddsCaps;
} DDSURFACEDESC;

#ifndef DDSCAPS_PRIMARYSURFACE
#define DDSCAPS_PRIMARYSURFACE 0x00000001
#endif

class IDirectDrawPalette {
public:
    int SetEntries(DWORD, DWORD, DWORD, const PALETTEENTRY*) { return 0; }
    int Release() { return 0; }
};

class IDirectDrawSurface {
public:
    int GetCaps(DDSCAPS* caps) {
        if (caps) {
            caps->dwCaps = 0;
        }
        return 0;
    }

    int SetPalette(IDirectDrawPalette*) { return 0; }
    int Release() { return 0; }
};

typedef IDirectDraw* LPDIRECTDRAW;
typedef IDirectDrawPalette* LPDIRECTDRAWPALETTE;
typedef IDirectDrawSurface* LPDIRECTDRAWSURFACE;
