/*
 * td_render.cpp — Real rendering implementations for GraphicBufferClass
 * and GraphicViewPortClass. These replace the stub no-ops with actual
 * 8-bit indexed pixel operations that feed into the SDL3 presenter.
 */

#include "function.h"
#include <cstdlib>
#include <cstring>

/* ---- GraphicBufferClass ---- */

GraphicBufferClass::GraphicBufferClass()
    : Buffer(nullptr), Width(0), Height(0), Pitch(0),
      XPos(0), YPos(0), LockCount(0), IsAllocated(FALSE) {}

GraphicBufferClass::GraphicBufferClass(int w, int h, void* buffer, long size)
    : Buffer(buffer), Width(w), Height(h), Pitch(w),
      XPos(0), YPos(0), LockCount(0), IsAllocated(FALSE) {
    if (!Buffer && w > 0 && h > 0) {
        Buffer = calloc(1, (size_t)w * h);
        IsAllocated = TRUE;
    }
    (void)size;
}

GraphicBufferClass::~GraphicBufferClass() {
    if (IsAllocated && Buffer) { free(Buffer); Buffer = nullptr; }
}

void GraphicBufferClass::Init(int w, int h, void* buffer, long size, int pitch) {
    if (IsAllocated && Buffer) free(Buffer);
    Buffer = buffer; Width = w; Height = h;
    Pitch = pitch ? pitch : w;
    IsAllocated = FALSE; LockCount = 0;
    (void)size;
}

void GraphicBufferClass::Clear(unsigned char color) {
    if (!Buffer) return;
    for (int y = 0; y < Height; y++)
        memset((unsigned char*)Buffer + y * Pitch, color, Width);
}

void GraphicBufferClass::Put_Pixel(int x, int y, unsigned char color) {
#ifdef USE_RENDER_BRIDGE
    {
        extern bool Draw_List_Maybe_Record_Pixel(const void*, int, int, int, int, int, int, unsigned char);
        if (Draw_List_Maybe_Record_Pixel(Buffer, XPos, YPos, Width, Height, x, y, color)) return;
    }
#endif
    if (Buffer && x >= 0 && x < Width && y >= 0 && y < Height)
        ((unsigned char*)Buffer)[y * Pitch + x] = color;
}

unsigned char GraphicBufferClass::Get_Pixel(int x, int y) {
    if (Buffer && x >= 0 && x < Width && y >= 0 && y < Height)
        return ((unsigned char*)Buffer)[y * Pitch + x];
    return 0;
}

void GraphicBufferClass::Fill_Rect(int x1, int y1, int x2, int y2, unsigned char color) {
#ifdef USE_RENDER_BRIDGE
    {
        extern bool Draw_List_Maybe_Record_Fill_Rect(const void*, int, int, int, int, int, int, int, int, unsigned char);
        if (Draw_List_Maybe_Record_Fill_Rect(Buffer, XPos, YPos, Width, Height, x1, y1, x2, y2, color)) return;
    }
#endif
    if (!Buffer || Width <= 0 || Height <= 0 || Pitch <= 0) return;
    if (x1 < 0) x1 = 0; if (y1 < 0) y1 = 0;
    if (x2 >= Width) x2 = Width - 1; if (y2 >= Height) y2 = Height - 1;
    if (x1 > x2 || y1 > y2) return;
    for (int y = y1; y <= y2; y++)
        memset((unsigned char*)Buffer + y * Pitch + x1, color, x2 - x1 + 1);
}

void GraphicBufferClass::Draw_Line(int x1, int y1, int x2, int y2, unsigned char color) {
#ifdef USE_RENDER_BRIDGE
    {
        extern bool Draw_List_Maybe_Record_Line(const void*, int, int, int, int, int, int, int, int, unsigned char);
        if (Draw_List_Maybe_Record_Line(Buffer, XPos, YPos, Width, Height, x1, y1, x2, y2, color)) return;
    }
#endif
    if (!Buffer) return;
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    while (true) {
        Put_Pixel(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x1 += sx; }
        if (e2 <= dx) { err += dx; y1 += sy; }
    }
}

void GraphicBufferClass::Draw_Rect(int x1, int y1, int x2, int y2, unsigned char color) {
#ifdef USE_RENDER_BRIDGE
    {
        extern bool Draw_List_Maybe_Record_Rect(const void*, int, int, int, int, int, int, int, int, unsigned char);
        if (Draw_List_Maybe_Record_Rect(Buffer, XPos, YPos, Width, Height, x1, y1, x2, y2, color)) return;
    }
#endif
    Draw_Line(x1, y1, x2, y1, color);
    Draw_Line(x2, y1, x2, y2, color);
    Draw_Line(x2, y2, x1, y2, color);
    Draw_Line(x1, y2, x1, y1, color);
}

/* ---- Font data block offsets (FNT format) ---- */
#define FONTINFOBLOCK       4
#define FONTOFFSETBLOCK     6
#define FONTWIDTHBLOCK      8
#define FONTDATABLOCK       10
#define FONTHEIGHTBLOCK     12
#define FONTINFOMAXHEIGHT   4
#define FONTINFOMAXWIDTH    5

int FontWidth = 8;
int FontHeight = 8;
char* FontWidthBlockPtr = nullptr;
void* FontPtr = nullptr;

static unsigned char _font_palette[16] = {0,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1};

/* Fallback 4x6 bitmap font used only when no FNT font is loaded */
static const unsigned char _mini_font[96][6] = {
    {0,0,0,0,0,0},       /* space */
    {4,4,4,0,4,0},       /* ! */
    {10,10,0,0,0,0},     /* " */
    {10,15,10,15,10,0},  /* # */
    {6,11,6,13,6,0},     /* $ */
    {9,2,4,2,9,0},       /* % */
    {4,10,4,11,13,0},    /* & */
    {4,4,0,0,0,0},       /* ' */
    {2,4,4,4,2,0},       /* ( */
    {4,2,2,2,4,0},       /* ) */
    {0,10,4,10,0,0},     /* * */
    {0,4,14,4,0,0},      /* + */
    {0,0,0,4,4,8},       /* , */
    {0,0,14,0,0,0},      /* - */
    {0,0,0,0,4,0},       /* . */
    {1,2,4,8,0,0},       /* / */
    {6,9,9,9,6,0},       /* 0 */
    {4,12,4,4,14,0},     /* 1 */
    {6,9,2,4,15,0},      /* 2 */
    {6,9,2,9,6,0},       /* 3 */
    {2,6,10,15,2,0},     /* 4 */
    {15,8,14,1,14,0},    /* 5 */
    {6,8,14,9,6,0},      /* 6 */
    {15,1,2,4,4,0},      /* 7 */
    {6,9,6,9,6,0},       /* 8 */
    {6,9,7,1,6,0},       /* 9 */
    {0,4,0,4,0,0},       /* : */
    {0,4,0,4,8,0},       /* ; */
    {2,4,8,4,2,0},       /* < */
    {0,15,0,15,0,0},     /* = */
    {8,4,2,4,8,0},       /* > */
    {6,9,2,0,2,0},       /* ? */
    {6,9,11,8,6,0},      /* @ */
    {6,9,15,9,9,0},      /* A */
    {14,9,14,9,14,0},    /* B */
    {6,9,8,9,6,0},       /* C */
    {14,9,9,9,14,0},     /* D */
    {15,8,14,8,15,0},    /* E */
    {15,8,14,8,8,0},     /* F */
    {6,8,11,9,6,0},      /* G */
    {9,9,15,9,9,0},      /* H */
    {14,4,4,4,14,0},     /* I */
    {7,2,2,10,4,0},      /* J */
    {9,10,12,10,9,0},    /* K */
    {8,8,8,8,15,0},      /* L */
    {9,15,15,9,9,0},     /* M */
    {9,13,11,9,9,0},     /* N */
    {6,9,9,9,6,0},       /* O */
    {14,9,14,8,8,0},     /* P */
    {6,9,9,11,7,0},      /* Q */
    {14,9,14,10,9,0},    /* R */
    {7,8,6,1,14,0},      /* S */
    {14,4,4,4,4,0},      /* T */
    {9,9,9,9,6,0},       /* U */
    {9,9,9,6,6,0},       /* V */
    {9,9,15,15,9,0},     /* W */
    {9,9,6,9,9,0},       /* X */
    {9,9,7,1,6,0},       /* Y */
    {15,1,6,8,15,0},     /* Z */
    {6,4,4,4,6,0},{8,4,2,4,8,0},{6,2,2,2,6,0},{4,10,0,0,0,0},{0,0,0,0,15,0},{4,2,0,0,0,0},
    /* lowercase a-z same as uppercase */
    {6,9,15,9,9,0},{14,9,14,9,14,0},{6,9,8,9,6,0},{14,9,9,9,14,0},{15,8,14,8,15,0},
    {15,8,14,8,8,0},{6,8,11,9,6,0},{9,9,15,9,9,0},{14,4,4,4,14,0},{7,2,2,10,4,0},
    {9,10,12,10,9,0},{8,8,8,8,15,0},{9,15,15,9,9,0},{9,13,11,9,9,0},{6,9,9,9,6,0},
    {14,9,14,8,8,0},{6,9,9,11,7,0},{14,9,14,10,9,0},{7,8,6,1,14,0},{14,4,4,4,4,0},
    {9,9,9,9,6,0},{9,9,9,6,6,0},{9,9,15,15,9,0},{9,9,6,9,9,0},{9,9,7,1,6,0},{15,1,6,8,15,0},
    {6,4,8,4,6,0},{4,4,4,4,4,0},{6,2,1,2,6,0},{5,10,0,0,0,0},{15,15,15,15,15,0},
};

int GraphicBufferClass::Print(char const* text, int x, int y, int fcolor, int bcolor) {
    if (!Buffer || !text) return 0;
#ifdef DEBUG
    static int print_count = 0;
    if (print_count++ < 10) {
        fprintf(stderr, "Print: \"%s\" at %d,%d color=%d buf=%dx%d\n",
                text, x, y, fcolor, Width, Height);
        fflush(stderr);
    }
#endif

    /* If no FNT font loaded, fall back to mini bitmap font */
    if (!FontPtr || !FontWidthBlockPtr) {
        int start_x = x;
        while (*text) {
            unsigned char ch = (unsigned char)*text++;
            if (ch < 32 || ch > 127) ch = '?';
            const unsigned char* glyph = _mini_font[ch - 32];
            for (int row = 0; row < 6; row++) {
                for (int col = 0; col < 4; col++) {
                    int px = x + col, py = y + row;
                    if (glyph[row] & (8 >> col))
                        Put_Pixel(px, py, (unsigned char)fcolor);
                    else if (bcolor != 0)
                        Put_Pixel(px, py, (unsigned char)bcolor);
                }
            }
            x += 5;
        }
        return x - start_x;
    }

    /*
     * Real FNT font rendering (ported from TXTPRNT.ASM).
     *
     * FNT format: header shorts at offsets 0..12, then blocks:
     *   FONTINFOBLOCK(4)    → info (maxheight at +4, maxwidth at +5)
     *   FONTOFFSETBLOCK(6)  → unsigned short per char → offset into data block
     *   FONTWIDTHBLOCK(8)   → unsigned char per char → pixel width
     *   FONTDATABLOCK(10)   → nibble-packed pixel data (2 pixels/byte, row-major)
     *   FONTHEIGHTBLOCK(12) → 2 bytes per char: [0]=top blank rows, [1]=char height
     *
     * Nibble packing: low nibble = left pixel, high nibble = right pixel.
     * Each nibble indexes into a 16-entry color translation table (ColorXlat).
     * Index 0 = background (transparent if bcolor==0), index 1 = foreground.
     */

    unsigned char const* fontbase = (unsigned char const*)FontPtr;
    unsigned short const* offset_block = (unsigned short const*)(fontbase + *(unsigned short*)(fontbase + FONTOFFSETBLOCK));
    unsigned char const* width_block  = (unsigned char const*)(fontbase + *(unsigned short*)(fontbase + FONTWIDTHBLOCK));
    /* offset_block values are absolute offsets from fontbase (not from data block) */
    unsigned short height_off = *(unsigned short*)(fontbase + FONTHEIGHTBLOCK);
    unsigned char const* height_block = height_off ? (fontbase + height_off) : nullptr;

    int max_height = FontHeight;

    /* Build color translation table: palette[nibble] → pixel color */
    unsigned char color_xlat[16];
    memcpy(color_xlat, _font_palette, 16);
    color_xlat[0] = (unsigned char)bcolor;
    color_xlat[1] = (unsigned char)fcolor;
    color_xlat[16 > 1 ? 1 : 0] = (unsigned char)fcolor; /* redundant but matches ASM */

    unsigned char* buf = (unsigned char*)Buffer;
    int pitch = Pitch;
    int start_x = x;

    while (*text) {
        unsigned char ch = (unsigned char)*text++;

        if (ch == '\r') {
            y += max_height + FontYSpacing;
            x = start_x;
            continue;
        }

        int char_width = width_block[ch];
        if (char_width == 0) continue;

        /* Height block: per-character top blank and actual data height */
        int top_blank = 0, char_height = max_height;
        if (height_block) {
            top_blank = height_block[ch * 2];
            char_height = height_block[ch * 2 + 1];
        }
        int bot_blank = max_height - top_blank - char_height;
        if (bot_blank < 0) bot_blank = 0;

        unsigned char const* char_data = fontbase + offset_block[ch];

        /* Draw top blank rows */
        if (bcolor != 0) {
            for (int row = 0; row < top_blank; row++) {
                int py = y + row;
                if (py >= 0 && py < Height) {
                    for (int col = 0; col < char_width; col++) {
                        int px = x + col;
                        if (px >= 0 && px < Width)
                            buf[py * pitch + px] = (unsigned char)bcolor;
                    }
                }
            }
        }

        /* Draw character data rows (nibble-packed: 2 pixels per byte) */
        for (int row = 0; row < char_height; row++) {
            int py = y + top_blank + row;
            if (py < 0 || py >= Height) {
                /* Skip this row's data */
                char_data += (char_width + 1) / 2;
                continue;
            }
            int col = 0;
            int cols_remaining = char_width;
            while (cols_remaining > 0) {
                unsigned char packed = *char_data++;
                unsigned char lo = packed & 0x0F;       /* left pixel */
                unsigned char hi = (packed >> 4) & 0x0F; /* right pixel */

                /* First pixel (low nibble) */
                unsigned char color = color_xlat[lo];
                int px = x + col;
                if (color != 0 && px >= 0 && px < Width)
                    buf[py * pitch + px] = color;
                else if (bcolor != 0 && px >= 0 && px < Width)
                    buf[py * pitch + px] = (unsigned char)bcolor;
                col++;
                cols_remaining--;
                if (cols_remaining <= 0) break;

                /* Second pixel (high nibble) */
                color = color_xlat[hi];
                px = x + col;
                if (color != 0 && px >= 0 && px < Width)
                    buf[py * pitch + px] = color;
                else if (bcolor != 0 && px >= 0 && px < Width)
                    buf[py * pitch + px] = (unsigned char)bcolor;
                col++;
                cols_remaining--;
            }
        }

        /* Draw bottom blank rows */
        if (bcolor != 0) {
            for (int row = 0; row < bot_blank; row++) {
                int py = y + top_blank + char_height + row;
                if (py >= 0 && py < Height) {
                    for (int col = 0; col < char_width; col++) {
                        int px = x + col;
                        if (px >= 0 && px < Width)
                            buf[py * pitch + px] = (unsigned char)bcolor;
                    }
                }
            }
        }

        x += char_width + FontXSpacing;
    }

    return x - start_x;
}

unsigned long GraphicBufferClass::Blit(GraphicViewPortClass& dest, int sx, int sy, int dx, int dy, int w, int h, BOOL trans) {
    if (!Buffer || !dest.Get_Buffer()) return 0;
    if (w == -1) w = Width;
    if (h == -1) h = Height;
    unsigned char* src_buf = (unsigned char*)Buffer;
    unsigned char* dst_buf = (unsigned char*)dest.Get_Buffer();
    int src_pitch = Pitch;
    int dst_pitch = dest.Get_Full_Pitch();
    for (int y = 0; y < h; y++) {
        int src_y = sy + y, dst_y = dy + y;
        if (src_y < 0 || src_y >= Height || dst_y < 0 || dst_y >= dest.Get_Height()) continue;
        if (!trans) {
            int src_x = (sx < 0) ? 0 : sx;
            int dst_x = (dx < 0) ? 0 : dx;
            int copy_w = w;
            if (src_x + copy_w > Width) copy_w = Width - src_x;
            if (dst_x + copy_w > dest.Get_Width()) copy_w = dest.Get_Width() - dst_x;
            if (copy_w > 0)
                memcpy(dst_buf + dst_y * dst_pitch + dst_x, src_buf + src_y * src_pitch + src_x, copy_w);
        } else {
            for (int x = 0; x < w; x++) {
                int src_x = sx + x, dst_x = dx + x;
                if (src_x < 0 || src_x >= Width || dst_x < 0 || dst_x >= dest.Get_Width()) continue;
                unsigned char pixel = src_buf[src_y * src_pitch + src_x];
                if (pixel != 0)
                    dst_buf[dst_y * dst_pitch + dst_x] = pixel;
            }
        }
    }
    return (unsigned long)(w * h);
}

unsigned long GraphicBufferClass::Blit(GraphicBufferClass& dest, int sx, int sy, int dx, int dy, int w, int h, BOOL trans) {
    return Blit(static_cast<GraphicViewPortClass&>(dest), sx, sy, dx, dy, w, h, trans);
}

void GraphicBufferClass::Scale(GraphicViewPortClass& dest, int sx, int sy, int dx, int dy, int sw, int sh, int dw, int dh, BOOL trans, char const*) {
    if (!Buffer || !dest.Get_Buffer() || dw <= 0 || dh <= 0) return;
    unsigned char* src_buf = (unsigned char*)Buffer;
    unsigned char* dst_buf = (unsigned char*)dest.Get_Buffer();
    for (int y = 0; y < dh; y++) {
        int src_y = sy + (y * sh) / dh;
        int dst_y = dy + y;
        if (src_y < 0 || src_y >= Height || dst_y < 0 || dst_y >= dest.Get_Height()) continue;
        for (int x = 0; x < dw; x++) {
            int src_x = sx + (x * sw) / dw;
            int dst_x = dx + x;
            if (src_x < 0 || src_x >= Width || dst_x < 0 || dst_x >= dest.Get_Width()) continue;
            unsigned char pixel = src_buf[src_y * Pitch + src_x];
            if (trans && pixel == 0) continue;
            dst_buf[dst_y * dest.Get_Full_Pitch() + dst_x] = pixel;
        }
    }
}

void GraphicBufferClass::Draw_Stamp(void const* icondata, int icon, int x, int y, void const* remap, int window) {
#ifdef USE_RENDER_BRIDGE
    {
        extern bool Draw_List_Maybe_Record_Stamp(void const*, int, int, int, void const*, int);
        if (Draw_List_Maybe_Record_Stamp(icondata, icon, x, y, remap, window)) {
            return;
        }
    }
#endif

    /*
     * Draw an icon from an icon set, clipped to a window.
     * The window parameter indexes into WindowList[] for offset and clipping.
     * WindowList: [WINDOWX(bytes), WINDOWY(pixels), WINDOWWIDTH(bytes), WINDOWHEIGHT(pixels)]
     * X values are in byte units (multiply by 8 for pixels).
     */
    if (!Buffer || !icondata) return;

    IControl_Type const* ictl = (IControl_Type const*)icondata;
    int icon_w = ictl->Width;
    int icon_h = ictl->Height;

    unsigned char* icons_p = IControl_Icons(icondata);
    unsigned char* map_p = IControl_Map(icondata);
    if (icon_w <= 0 || icon_h <= 0 || !icons_p) return;

    /* Map logical icon number through the map table */
    int physical = icon;
    if (map_p) {
        unsigned char mapped = map_p[icon];
        if (mapped == 0xFF) return; /* transparent/unused icon */
        physical = mapped;
    }

    /* Get pointer to the icon pixel data */
    unsigned char const* src = &icons_p[physical * icon_w * icon_h];

    /* Check for transparency flag */
    unsigned char const* trans_flags = nullptr;
    if (ictl->TransFlag) {
        trans_flags = (unsigned char const*)icondata + ictl->TransFlag;
    }
    bool has_transparency = trans_flags ? (trans_flags[physical] != 0) : false;

    /* Remap table (256-byte color translation) */
    unsigned char const* remap_table = (unsigned char const*)remap;

    /* Add window Y offset to match CC_Draw_Shape's draw_window origin.
    ** Coord_To_Pixel returns viewport-relative coordinates. Both terrain
    ** (Draw_Stamp) and objects (CC_Draw_Shape) need the tab bar Y offset. */
    extern int WindowList[][8];
    int win_y = WindowList[window][1];  /* WINDOWY = tab height (8px) */

    for (int dy = 0; dy < icon_h; dy++) {
        int py = win_y + y + dy;
        if (py < 0 || py >= Height) continue;
        for (int dx = 0; dx < icon_w; dx++) {
            int px = x + dx;
            if (px < 0 || px >= Width) continue;
            unsigned char pixel = src[dy * icon_w + dx];
            if (has_transparency && pixel == 0) continue;
            if (remap_table) pixel = remap_table[pixel];
            ((unsigned char*)Buffer)[py * Pitch + px] = pixel;
        }
    }
}


/* ---- GraphicViewPortClass ---- */

GraphicViewPortClass::GraphicViewPortClass() : GraphicBufferClass() {}

GraphicViewPortClass::GraphicViewPortClass(GraphicBufferClass* gb, int x, int y, int w, int h) : GraphicBufferClass() {
    if (gb && gb->Get_Buffer()) {
        Buffer = (unsigned char*)gb->Get_Buffer() + y * gb->Get_Full_Pitch() + x;
        Width = w; Height = h; Pitch = gb->Get_Full_Pitch(); XPos = x; YPos = y;
    }
}

GraphicViewPortClass::~GraphicViewPortClass() { Buffer = nullptr; IsAllocated = FALSE; }

void GraphicViewPortClass::Put_Pixel(int x, int y, unsigned char color) { GraphicBufferClass::Put_Pixel(x, y, color); }
unsigned char GraphicViewPortClass::Get_Pixel(int x, int y) { return GraphicBufferClass::Get_Pixel(x, y); }
void GraphicViewPortClass::Clear(unsigned char color) { GraphicBufferClass::Clear(color); }
void GraphicViewPortClass::Fill_Rect(int x1, int y1, int x2, int y2, unsigned char c) { GraphicBufferClass::Fill_Rect(x1, y1, x2, y2, c); }
void GraphicViewPortClass::Remap(int, int, int, int, void const*) {}

long GraphicViewPortClass::To_Buffer(int x, int y, int w, int h, void* buffer, long size) {
    if (!Buffer || !buffer) return 0;
    unsigned char* src = (unsigned char*)Buffer;
    unsigned char* dst = (unsigned char*)buffer;
    long copied = 0;
    for (int row = 0; row < h && copied < size; row++) {
        int sy = y + row;
        if (sy < 0 || sy >= Height) continue;
        int bytes = (w < Width - x) ? w : Width - x;
        if (bytes <= 0) continue;
        if (copied + bytes > size) bytes = (int)(size - copied);
        memcpy(dst + copied, src + sy * Pitch + x, bytes);
        copied += bytes;
    }
    return copied;
}

void GraphicViewPortClass::Draw_Line(int x1, int y1, int x2, int y2, unsigned char color) {
    GraphicBufferClass::Draw_Line(x1, y1, x2, y2, color);
}
void GraphicViewPortClass::Draw_Rect(int x1, int y1, int x2, int y2, unsigned char color) {
    GraphicBufferClass::Draw_Rect(x1, y1, x2, y2, color);
}
int GraphicViewPortClass::Print(char const* text, int x, int y, int fcolor, int bcolor) {
    return GraphicBufferClass::Print(text, x, y, fcolor, bcolor);
}

unsigned long GraphicViewPortClass::Blit(GraphicViewPortClass& dest, int sx, int sy, int dx, int dy, int w, int h, BOOL trans) {
    return GraphicBufferClass::Blit(dest, sx, sy, dx, dy, w, h, trans);
}
void GraphicViewPortClass::Scale(GraphicViewPortClass& dest, int sx, int sy, int dx, int dy, int sw, int sh, int dw, int dh, BOOL trans, char const* remap) {
    GraphicBufferClass::Scale(dest, sx, sy, dx, dy, sw, sh, dw, dh, trans, remap);
}
void GraphicViewPortClass::Draw_Stamp(void const* icondata, int icon, int x, int y, void const* remap, int window) {
    GraphicBufferClass::Draw_Stamp(icondata, icon, x, y, remap, window);
}

void GraphicBufferClass::Texture_Fill_Rect(int x1, int y1, int w, int h, unsigned char* pattern, int pw, int ph) {
    if (!Buffer || !pattern || pw <= 0 || ph <= 0) return;
    unsigned char* buf = (unsigned char*)Buffer;
    for (int y = y1; y <= y1 + h; y++) {
        if (y < 0 || y >= Height) continue;
        int src_y = (y - y1) % ph;
        for (int x = x1; x <= x1 + w; x++) {
            if (x < 0 || x >= Width) continue;
            int src_x = (x - x1) % pw;
            unsigned char pixel = pattern[src_y * pw + src_x];
            if (pixel != 0)
                buf[y * Pitch + x] = pixel;
        }
    }
}

void GraphicViewPortClass::Texture_Fill_Rect(int x1, int y1, int w, int h, unsigned char* pattern, int pw, int ph) {
    GraphicBufferClass::Texture_Fill_Rect(x1, y1, w, h, pattern, pw, ph);
}


/* ---- BufferClass ---- */

BufferClass::BufferClass(void* b, long s) : Buffer(b), Size(s), IsAllocated(FALSE) {}
BufferClass::BufferClass(long s) : Buffer(calloc(1, s)), Size(s), IsAllocated(TRUE) {}
BufferClass::~BufferClass() { if (IsAllocated && Buffer) free(Buffer); }


/* ---- Buffer/page transfer ---- */

void Buffer_To_Page(int x, int y, int w, int h, void* buffer, GraphicViewPortClass& page) {
    if (!buffer || !page.Get_Buffer()) return;
    unsigned char* src = (unsigned char*)buffer;
    unsigned char* dst = (unsigned char*)page.Get_Buffer();
    for (int row = 0; row < h; row++) {
        int dy = y + row;
        if (dy < 0 || dy >= page.Get_Height()) continue;
        int bytes = (w < page.Get_Width() - x) ? w : page.Get_Width() - x;
        if (bytes <= 0) continue;
        memcpy(dst + dy * page.Get_Full_Pitch() + x, src + row * w, bytes);
    }
}

void Buffer_Put_Pixel(GraphicBufferClass& buf, int x, int y, unsigned char color) {
    buf.Put_Pixel(x, y, color);
}
unsigned char Buffer_Get_Pixel(GraphicBufferClass& buf, int x, int y) {
    return buf.Get_Pixel(x, y);
}


/* ---- Logic page management ---- */

GraphicViewPortClass* LogicPage = nullptr;

GraphicViewPortClass* Set_Logic_Page(GraphicViewPortClass& page) {
    GraphicViewPortClass* old = LogicPage;
    LogicPage = &page;
    return old;
}
GraphicViewPortClass* Set_Logic_Page(GraphicViewPortClass* page) {
    GraphicViewPortClass* old = LogicPage;
    LogicPage = page;
    return old;
}
GraphicViewPortClass* Set_Logic_Page(GraphicBufferClass& page) {
    return Set_Logic_Page(reinterpret_cast<GraphicViewPortClass*>(&page));
}
GraphicViewPortClass* Set_Logic_Page(GraphicBufferClass* page) {
    return Set_Logic_Page(reinterpret_cast<GraphicViewPortClass*>(page));
}


/* ---- Icon set management ---- */

/*
 * Register_Icon_Set — fix up offset fields in the IControl_Type header
 * to be absolute pointers into the icon data block.
 */
/* Register_Icon_Set — no-op, offsets resolved at access time via IControl_Icons/Map helpers */
void Register_Icon_Set(void* iconset, BOOL) {
    (void)iconset;
}

void* Get_Icon_Set_Map(void* iconset) {
    if (!iconset) return nullptr;
    return (void*)IControl_Map(iconset);
}

void Invalidate_Cached_Icons(void) {}


/* ---- Font system (from remastered WIN32LIB) ---- */

void* Set_Font(void const* fontptr) {
    void* oldfont = FontPtr;
    if (fontptr) {
        FontPtr = (void*)fontptr;
        char const* base = (char const*)fontptr;
        FontWidthBlockPtr = (char*)fontptr + *(unsigned short*)(base + FONTWIDTHBLOCK);
        char const* infoblock = base + *(unsigned short*)(base + FONTINFOBLOCK);
        FontHeight = (unsigned char)*(infoblock + FONTINFOMAXHEIGHT);
        FontWidth = (unsigned char)*(infoblock + FONTINFOMAXWIDTH);
    }
    return oldfont;
}

int Char_Pixel_Width(char chr) {
    if (!FontWidthBlockPtr) return 5;
    return (unsigned char)*(FontWidthBlockPtr + (unsigned char)chr) + FontXSpacing;
}

int String_Pixel_Width(char const* string) {
    if (!string) return 0;
    int width = 0, largest = 0;
    while (*string) {
        if (*string == '\r') {
            string++;
            if (width > largest) largest = width;
            width = 0;
        } else {
            width += Char_Pixel_Width(*string++);
        }
    }
    if (width > largest) largest = width;
    return largest;
}

int Font_Height(void) { return FontHeight; }


/* ---- Font rendering (Print) using FNT format ---- */

void Set_Font_Palette_Range(void const* palette, int start, int end) {
    if (palette) {
        for (int i = start; i <= end && i < 16; i++) {
            _font_palette[i] = ((unsigned char const*)palette)[i];
        }
    }
}

void const* Get_Font_Palette_Ptr(void) { return _font_palette; }


/* ---- PCX file loading ---- */

void Load_Title_Screen(char* name, GraphicViewPortClass* video_page, unsigned char* palette) {
    if (!name || !video_page) return;

    /* Try the requested name, then fall back HTITLE→TITLE for legacy data.
     * Use Is_Available first, then try Open directly (MIX files sometimes
     * need direct Open to work). */
    char try_name[64];
    strncpy(try_name, name, sizeof(try_name) - 1);
    try_name[sizeof(try_name) - 1] = 0;

    CCFileClass file(try_name);
    if (!file.Is_Available() && try_name[0] == 'H') {
        memmove(try_name, try_name + 1, strlen(try_name));
        file.Set_Name(try_name);
    }
    if (!file.Is_Available()) {
        fprintf(stderr, "Load_Title_Screen: %s not found\n", name);
        /* Set a basic C&C palette so menu text is visible even without background */
        if (palette) {
            memset(palette, 0, 768);
            /* Entry 1: dark gray background placeholder */
            palette[3] = 10; palette[4] = 10; palette[5] = 12;
            /* Standard C&C green (color 13 used for menu text) */
            palette[13*3+0] = 0; palette[13*3+1] = 48; palette[13*3+2] = 0;
            /* White for general text */
            palette[15*3+0] = 63; palette[15*3+1] = 63; palette[15*3+2] = 63;
            /* C&C gold/yellow button gradient (colors 157-159) */
            palette[157*3+0] = 40; palette[157*3+1] = 32; palette[157*3+2] = 0;
            palette[158*3+0] = 50; palette[158*3+1] = 40; palette[158*3+2] = 0;
            palette[159*3+0] = 60; palette[159*3+1] = 50; palette[159*3+2] = 10;
        }
        return;
    }
    file.Open(READ);

    /* Read PCX header (128 bytes) */
    unsigned char header[128];
    if (file.Read(header, 128) != 128) { file.Close(); return; }

    int pcx_width = (header[8] | (header[9]<<8)) - (header[4] | (header[5]<<8)) + 1;
    int pcx_height = (header[10] | (header[11]<<8)) - (header[6] | (header[7]<<8)) + 1;
    int bytes_per_line = header[66] | (header[67]<<8);

    if (pcx_width <= 0 || pcx_height <= 0 || pcx_width > 1024 || pcx_height > 1024) {
        file.Close(); return;
    }

    /* Decode RLE pixel data */
    unsigned char* pixels = (unsigned char*)video_page->Get_Buffer();
    int pitch = video_page->Get_Full_Pitch();
    int buf_w = video_page->Get_Width();
    int buf_h = video_page->Get_Height();

    if (!pixels) { file.Close(); return; }

    /* Scale factor: if PCX is bigger than buffer, scale down (e.g. 640→320) */
    int scale = 1;
    if (pcx_width > buf_w && buf_w > 0)
        scale = pcx_width / buf_w;

    /* Center the image horizontally if buffer is wider than the scaled PCX */
    int img_w = pcx_width / scale;
    int x_offset = (buf_w > img_w) ? (buf_w - img_w) / 2 : 0;

    /* Clear the whole buffer so side margins are black when centering */
    if (x_offset > 0) {
        memset(pixels, 0, pitch * buf_h);
    }

    for (int y = 0; y < pcx_height; y++) {
        int x = 0;
        int dy = y / scale; /* scaled destination Y */
        while (x < bytes_per_line) {
            unsigned char byte;
            if (file.Read(&byte, 1) != 1) goto done;
            if ((byte & 0xC0) == 0xC0) {
                int count = byte & 0x3F;
                if (file.Read(&byte, 1) != 1) goto done;
                for (int i = 0; i < count && x < bytes_per_line; i++, x++) {
                    int dx = x / scale + x_offset;
                    if (dy < buf_h && dx < buf_w && (x % scale == 0) && (y % scale == 0))
                        pixels[dy * pitch + dx] = byte;
                }
            } else {
                int dx = x / scale + x_offset;
                if (dy < buf_h && dx < buf_w && (x % scale == 0) && (y % scale == 0))
                    pixels[dy * pitch + dx] = byte;
                x++;
            }
        }
    }
done:

#ifdef DEBUG
    {
        int nonzero = 0;
        for (int i = 0; i < pitch * pcx_height && i < pitch * buf_h; i++)
            if (pixels[i]) nonzero++;
        fprintf(stderr, "Load_Title_Screen: %s %dx%d bpl=%d buf=%dx%d nonzero=%d\n",
                name, pcx_width, pcx_height, bytes_per_line, video_page->Get_Width(), video_page->Get_Height(), nonzero);
        fflush(stderr);
    }
#endif

    /* Read palette from end of file (last 769 bytes: 0x0C marker + 768 RGB) */
    if (palette) {
        file.Seek(-769, SEEK_END);
        unsigned char marker;
        file.Read(&marker, 1);
        if (marker == 0x0C) {
            unsigned char pal768[768];
            file.Read(pal768, 768);
            /* PCX palette is 8-bit, convert to 6-bit VGA DAC */
            for (int i = 0; i < 768; i++) {
                palette[i] = pal768[i] >> 2;
            }
        }
    }

    file.Close();
}
