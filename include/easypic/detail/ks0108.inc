/* KS0108 controller driver shared by the parallel and MCP23S17 transports.
 * EP_KS(n) prefixes private state and functions for this instance. SPDX-License-Identifier: MIT */
static unsigned char EP_KS(side), EP_KS(column), EP_KS(page);
static const unsigned char *EP_KS(font);
static unsigned char EP_KS(fw), EP_KS(fh);
static unsigned int EP_KS(first);
#define EP_KS_SEEK(s,x,p) do { EP_KS(bus)(s,0,(unsigned char)(0xb8u | (p))); \
                                EP_KS(bus)(s,0,(unsigned char)(0x40u | ((x) & 63u))); } while (0)

static void EP_KS(init_controller)(void) {
    for (unsigned char side = 0; side < 2u; ++side) {
        EP_KS(bus)(side,0,0x3f); EP_KS(bus)(side,0,0xc0);
        EP_KS_SEEK(side,0,0);
    }
    EP_KS(side) = EP_KS(column) = EP_KS(page) = 0;
    EP_KS_SELECT(0);
    EP_KS(font) = ep_font5x7; EP_KS(fw) = 5; EP_KS(fh) = 7; EP_KS(first) = 32;
}
static void EP_KS(set_side)(unsigned char x) { EP_KS(side) = x >= 64u; EP_KS_SELECT(EP_KS(side)); }
static void EP_KS(set_x)(unsigned char x) {
    EP_KS(column) = x & 63u; EP_KS(bus)(EP_KS(side), 0, (unsigned char)(0x40u | EP_KS(column)));
}
static void EP_KS(set_page)(unsigned char p) {
    EP_KS(page) = p & 7u; EP_KS(bus)(EP_KS(side), 0, (unsigned char)(0xb8u | EP_KS(page)));
}
static unsigned char EP_KS(raw)(unsigned char data, unsigned char read) {
    unsigned char side = EP_KS(side);
    EP_KS_SEEK(side,EP_KS(column),EP_KS(page));
    EP_KS(column) = (unsigned char)((EP_KS(column) + 1u) & 63u);
    if (read) EP_KS(bus)(side,2,0); /* dummy load of display output latch */
    return EP_KS(bus)(side,read ? 2u : 1u,data);
}
static void EP_KS(fill)(unsigned char pattern) {
    for (unsigned char side = 0; side < 2u; ++side) {
        for (unsigned char page = 0; page < 8u; ++page) {
            EP_KS_SEEK(side,0,page);
            for (unsigned char x = 0; x < 64u; ++x) EP_KS(bus)(side,1,pattern);
        }
    }
}
static void EP_KS(dot)(int x, int y, unsigned char color) {
    if ((unsigned)x >= 128u || (unsigned)y >= 64u || color > 2u) return;
    unsigned char side = x >= 64, col = (unsigned char)x & 63u, page = (unsigned char)y >> 3;
    unsigned char mask = (unsigned char)(1u << ((unsigned)y & 7u));
    EP_KS_SEEK(side,col,page);
    EP_KS(bus)(side,2,0); /* latch current display RAM */
    unsigned char data = EP_KS(bus)(side,2,0);
    if (color == 2u) data ^= mask;
    else if (color) data |= mask;
    else data &= (unsigned char)~mask;
    EP_KS(bus)(side,0,(unsigned char)(0x40u | col));
    EP_KS(bus)(side,1,data);
}
static void EP_KS(set_font)(const void *font, unsigned char w, unsigned char h, unsigned int first) {
    if (!font || !w || w > 128u || !h || h > 64u) return;
    EP_KS(font) = (const unsigned char *)font;
    EP_KS(fw) = w; EP_KS(fh) = h; EP_KS(first) = first;
}
static void EP_KS(text)(const char *text, unsigned char single, unsigned char x,
                        unsigned char page, unsigned char color) {
    unsigned int pos = x;
    unsigned char width = EP_KS(fw), pages = (unsigned char)((EP_KS(fh) + 7u) >> 3);
    if (!width || color > 2u) return;
    while (pos < 128u && page < 8u) {
        unsigned char ch = text ? (unsigned char)*text++ : single;
        if (text && !ch) return;
        if (ch < EP_KS(first) || (EP_KS(font) == ep_font5x7 && ch > 126u)) ch = '?';
        if (ch < EP_KS(first)) return;
        uint16_t index = (uint16_t)((ch - EP_KS(first)) * width * pages);
        for (unsigned char p = 0; p < pages && page + p < 8; ++p) {
            for (unsigned int col = 0; col <= width && pos + col < 128u; ++col) {
                unsigned char xp = (unsigned char)(pos + col), side = xp >= 64u;
                unsigned char b = col == width ? 0 : EP_KS(font)[index++];
                EP_KS_SEEK(side,xp,(unsigned char)(page+p));
                if (color == 2u) {
                    EP_KS(bus)(side,2,0);
                    b ^= EP_KS(bus)(side,2,0);
                    EP_KS(bus)(side,0,(unsigned char)(0x40u | (xp & 63u)));
                } else if (!color) b = (unsigned char)~b;
                EP_KS(bus)(side,1,b);
            }
            index = (uint16_t)(((ch - EP_KS(first)) * pages + p + 1u) * width);
        }
        if (!text) return;
        pos += width + 1u;
    }
}
static void EP_KS(image)(const unsigned char *data) {
    for (unsigned char page=0; page<8u; ++page)
        for (unsigned char side=0; side<2u; ++side) {
            EP_KS_SEEK(side,0,page);
            for (unsigned char n=0; n<64u; ++n) EP_KS(bus)(side,1,*data++);
        }
}
static void EP_KS(partial)(unsigned int x, unsigned int y, unsigned int w, unsigned int h,
                           unsigned int stride, unsigned int source_h, const unsigned char *image) {
    if (x >= 128u || y >= 64u) return;
    if (w > 128u-x) w = 128u-x;
    if (h > 64u-y) h = 64u-y;
    if (w > stride) w = stride;
    if (h > source_h) h = source_h;
    for (unsigned int row=0; row<h; ++row) {
        unsigned char mask = (unsigned char)(1u << (row & 7u));
        for (unsigned int col=0; col<w; ++col)
            EP_KS(dot)((int)(x+col),(int)(y+row),(image[(row>>3)*stride+col] & mask) != 0);
    }
}
typedef char *(*EP_KS(reader_t))(unsigned long offset, unsigned int count, unsigned int *actual);
static EP_KS(reader_t) EP_KS(reader);
static void EP_KS(set_reader)(EP_KS(reader_t) reader) { EP_KS(reader) = reader; }
static void EP_KS(external)(unsigned int x, unsigned int y, unsigned int w, unsigned int h,
                            unsigned int stride, unsigned int source_h, unsigned long base) {
    if (!EP_KS(reader) || x >= 128u || y >= 64u) return;
    if (w > 128u-x) w = 128u-x;
    if (h > 64u-y) h = 64u-y;
    if (w > stride) w = stride;
    if (h > source_h) h = source_h;
    for (unsigned int row = 0; row < h; row += 8u) {
        unsigned int col = 0;
        while (col < w) {
            unsigned int count = 0, wanted = w - col;
            char *bytes = EP_KS(reader)(base + (unsigned long)(row >> 3)*stride + col, wanted, &count);
            if (!bytes || !count || count > wanted) return;
            while (count--) {
                unsigned char data = (unsigned char)*bytes++;
                for (unsigned int bit = 0; bit < 8u && row + bit < h; ++bit) {
                    EP_KS(dot)((int)(x+col),(int)(y+row+bit),data & 1u);
                    data >>= 1;
                }
                ++col;
            }
        }
    }
}
#define EP_GFX(n) EP_KS(n)
#define EP_GFX_WIDTH 128u
#define EP_GFX_HEIGHT 64u
#define EP_GFX_PIXEL(x,y,c) EP_KS(dot)(x,y,c)
#include "raster.inc"
#undef EP_KS_SEEK
