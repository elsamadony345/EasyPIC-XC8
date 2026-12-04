/* T6963C VRAM operations. EP_TC prefixes instances. Bus ops: command=0, data
 * write=1, status wait=2, data read=3. SPDX-License-Identifier: MIT */
#ifndef EP_TC_STORAGE
#define EP_TC_STORAGE(n) EP_TC(n)
static unsigned int EP_TC(width), EP_TC(gr_size), EP_TC(txt_size), EP_TC(gr), EP_TC(txt);
static unsigned char EP_TC(height), EP_TC(cell), EP_TC(stride), EP_TC(display);
typedef char *(*EP_TC(reader_t))(unsigned long, unsigned int, unsigned int *);
static EP_TC(reader_t) EP_TC(reader);
#endif
#define EP_TC_PTR(address,cmd) do { unsigned int ep_addr = (address); \
    EP_TC(io)(1,(unsigned char)ep_addr); EP_TC(io)(1,(unsigned char)(ep_addr >> 8)); EP_TC(io)(0,cmd); \
} while (0)

static void EP_TC(ptr)(unsigned int address,unsigned char command) { EP_TC_PTR(address,command); }
static void EP_TC(set_reader)(EP_TC(reader_t) reader) { EP_TC_STORAGE(reader) = reader; }
static void EP_TC(config)(unsigned int width,unsigned char height,unsigned char cell) {
    EP_TC_STORAGE(width) = EP_TC_STORAGE(height) = EP_TC_STORAGE(stride) = 0;
    EP_TC_STORAGE(gr_size) = EP_TC_STORAGE(txt_size) = 0;
    if (cell < 5u || cell > 8u || !width || !height || width > 2040u) return;
    unsigned int stride = (width + cell - 1u) / cell;
    unsigned int lines = (height+7u)/8u;
    if (stride > 255u || (unsigned long)stride*(height+lines) > 32768UL) return;
    EP_TC_STORAGE(width)=width; EP_TC_STORAGE(height)=height; EP_TC_STORAGE(cell)=cell; EP_TC_STORAGE(stride)=(unsigned char)stride;
    EP_TC_STORAGE(gr_size) = stride*height; EP_TC_STORAGE(txt_size) = stride*lines;
    EP_TC_STORAGE(gr)=0; EP_TC_STORAGE(txt)=EP_TC_STORAGE(gr_size);
    EP_TC_PTR(0,0x42); EP_TC_PTR(stride,0x43); /* graphic home and area */
    EP_TC_PTR(EP_TC_STORAGE(txt),0x40); EP_TC_PTR(stride,0x41);
    EP_TC(io)(0,0x80); /* internal character ROM, text OR graphics */
    EP_TC_STORAGE(display)=0x9c; EP_TC(io)(0,EP_TC_STORAGE(display));
}
static void EP_TC(fill)(unsigned char value,unsigned int addr,unsigned int count) {
    EP_TC_PTR(addr,0x24);
    while (count--) { EP_TC(io)(1,value); EP_TC(io)(0,0xc0); }
}
static void EP_TC(panel_fill)(unsigned char data) {
    EP_TC(fill)(data,EP_TC_STORAGE(gr),EP_TC_STORAGE(gr_size)); EP_TC(fill)(data,EP_TC_STORAGE(txt),EP_TC_STORAGE(txt_size));
}
static void EP_TC(panel)(unsigned char n,unsigned char graphics,unsigned char show) {
    if (n > 1u) return;
    unsigned int start = n ? EP_TC_STORAGE(gr_size)+EP_TC_STORAGE(txt_size) : 0u;
    if (!graphics) start += EP_TC_STORAGE(gr_size);
    if (show) { EP_TC_PTR(start,graphics ? 0x42u : 0x40u); }
    else if (graphics) EP_TC_STORAGE(gr)=start;
    else EP_TC_STORAGE(txt)=start;
}
static void EP_TC(enable)(unsigned char mask,unsigned char on) {
    if (on) EP_TC_STORAGE(display) |= mask; else EP_TC_STORAGE(display) &= (unsigned char)~mask;
    EP_TC(io)(0,EP_TC_STORAGE(display));
}
static void EP_TC(cursor)(unsigned char x,unsigned char y) {
    EP_TC(io)(1,x); EP_TC(io)(1,y); EP_TC(io)(0,0x21);
}
/* T6963C bit set/reset act on VRAM at the current address. */
#define EP_TC_BIT(bit,color) do { unsigned char ep_col=(color), ep_bit=(bit)&7u; \
    if (ep_col == 2u) { EP_TC(io)(0,0xc5); ep_col = !(EP_TC(io)(3,0) & (1u << ep_bit)); } \
    EP_TC(io)(0,(unsigned char)((ep_col ? 0xf8u : 0xf0u) | ep_bit)); \
} while (0)
static void EP_TC(bit)(unsigned char bit,unsigned char color) { EP_TC_BIT(bit,color); }
static void EP_TC(dot)(int x,int y,unsigned char color) {
    if ((unsigned)x>=EP_TC_STORAGE(width) || (unsigned)y>=EP_TC_STORAGE(height) || color>2u) return;
    unsigned int address = EP_TC_STORAGE(gr) + (unsigned)y*EP_TC_STORAGE(stride) + (unsigned)x/EP_TC_STORAGE(cell);
    unsigned char bit = (unsigned char)(EP_TC_STORAGE(cell)-1u-(unsigned)x%EP_TC_STORAGE(cell));
    EP_TC_PTR(address,0x24); EP_TC_BIT(bit,color);
}
static void EP_TC(text_run)(const void *text,unsigned char ch,unsigned char x,unsigned char y,unsigned char mode) {
    const unsigned char *p=(const unsigned char *)text;
    if (x>=EP_TC_STORAGE(stride) || y>=(EP_TC_STORAGE(height)+7u)/8u) return;
    EP_TC(io)(0,(unsigned char)(0x80u | (mode & 0x0fu)));
    EP_TC_PTR(EP_TC_STORAGE(txt)+(unsigned)y*EP_TC_STORAGE(stride)+x,0x24);
    do {
        if (p) { ch=*p++; if (!ch) return; }
        EP_TC(io)(1,ch < 32u ? 0 : (unsigned char)(ch-32u));
        EP_TC(io)(0,0xc0);
    } while (p && ++x < EP_TC_STORAGE(stride));
}
static void EP_TC(image)(const unsigned char *data,unsigned long offset,unsigned char external) {
    unsigned int remain=EP_TC_STORAGE(gr_size);
    EP_TC_PTR(EP_TC_STORAGE(gr),0x24);
    while (remain) {
        unsigned int count=remain;
        if (external) {
            if (!EP_TC_STORAGE(reader)) return;
            data=(const unsigned char *)EP_TC_STORAGE(reader)(offset,remain,&count);
            if (!data || !count || count>remain) return;
            offset+=count;
        }
        remain-=count;
        while (count--) { EP_TC(io)(1,*data++); EP_TC(io)(0,0xc0); }
    }
}
static void EP_TC(partial)(unsigned int x,unsigned int y,unsigned int w,unsigned int h,
                           unsigned int source_w,unsigned int source_h,const unsigned char *source,
                           unsigned long base,unsigned char external) {
    if (external == 2u) { source_w=w; source_h=h; external=0; } /* packed sprite */
    if (x>=EP_TC_STORAGE(width) || y>=EP_TC_STORAGE(height) || (external && !EP_TC_STORAGE(reader))) return;
    if (w>EP_TC_STORAGE(width)-x) w=EP_TC_STORAGE(width)-x;
    if (h>EP_TC_STORAGE(height)-y) h=EP_TC_STORAGE(height)-y;
    if (w>source_w) w=source_w;
    if (h>source_h) h=source_h;
    unsigned int stride=source_w/EP_TC_STORAGE(cell) + (source_w%EP_TC_STORAGE(cell)!=0);
    for (unsigned int row=0;row<h;++row) {
        unsigned char data=0, mask=0;
        for (unsigned int col=0;col<w;++col) {
            if (!mask) {
                unsigned long off=(unsigned long)row*stride+col/EP_TC_STORAGE(cell);
                if (external) {
                    unsigned int count=0;
                    char *byte=EP_TC_STORAGE(reader)(base+off,1,&count);
                    if (!byte || count!=1u) return;
                    data=(unsigned char)*byte;
                } else data=source[(unsigned int)off];
                mask=(unsigned char)(1u<<(EP_TC_STORAGE(cell)-1u));
            }
            EP_TC(dot)((int)(x+col),(int)(y+row),(data & mask)!=0);
            mask >>= 1;
        }
    }
}
#define EP_GFX(n) EP_TC(n)
#define EP_GFX_WIDTH EP_TC_STORAGE(width)
#define EP_GFX_HEIGHT EP_TC_STORAGE(height)
#define EP_GFX_PIXEL(x,y,c) EP_TC(dot)(x,y,c)
#include "raster.inc"
#undef EP_TC_PTR
#undef EP_TC_BIT

#undef EP_TC_STORAGE
