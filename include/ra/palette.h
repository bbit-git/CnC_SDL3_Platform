/*
 * palette.h — RA palette API compatibility header.
 *
 * The imported RA tree still includes "palette.h", but the active
 * class definition lives in palettec.h. Keep the old function surface
 * available here so preserved engine code can build unchanged.
 */
#pragma once

#include "ra_platform.h"

void __cdecl Set_Palette(void* palette);
void __cdecl Set_Palette_Color(void* palette, int color, void* data);
void Fade_Palette_To(void* palette1, unsigned int delay, void (*callback)());
void __cdecl Load_Palette(char* palette_file_name, void* palette_pointer);
void __cdecl Morph_Palette(void* src_palette, void* dst_palette, unsigned int delay, void* callback);

extern "C" {
void __cdecl Set_Palette_Range(void* palette);
BOOL __cdecl Bump_Color(void* palette, int changable, int target);
extern unsigned char CurrentPalette[];
}
