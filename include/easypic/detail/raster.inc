/* Instantiate with EP_GFX(name), EP_GFX_WIDTH, EP_GFX_HEIGHT and EP_GFX_PIXEL.
 * All coordinates passed to the controller are clipped. SPDX-License-Identifier: MIT */
static void EP_GFX(line)(int x, int y, int x2, int y2, unsigned char color) {
    /* The public endpoint range is the visible screen. Bound the signed error. */
    if ((unsigned)x >= EP_GFX_WIDTH || (unsigned)x2 >= EP_GFX_WIDTH ||
        (unsigned)y >= EP_GFX_HEIGHT || (unsigned)y2 >= EP_GFX_HEIGHT) return;
    int dx = x2 >= x ? x2 - x : x - x2;
    int dy = y2 >= y ? y - y2 : y2 - y;
    int sx = x < x2 ? 1 : -1, sy = y < y2 ? 1 : -1, error = dx + dy;
    for (;;) {
        EP_GFX_PIXEL(x, y, color);
        if (x == x2 && y == y2) break;
        int twice = 2 * error;
        if (twice >= dy) { error += dy; x += sx; }
        if (twice <= dx) { error += dx; y += sy; }
    }
}

static void EP_GFX(axis)(int start, int end, int pos, unsigned char color, unsigned char vertical) {
    unsigned int limit = vertical ? EP_GFX_HEIGHT : EP_GFX_WIDTH;
    if ((unsigned)start >= limit || (unsigned)end >= limit ||
        (unsigned)pos >= (vertical ? EP_GFX_WIDTH : EP_GFX_HEIGHT)) return;
    int step = start <= end ? 1 : -1;
    for (;;) {
        if (vertical) EP_GFX_PIXEL(pos, start, color);
        else EP_GFX_PIXEL(start, pos, color);
        if (start == end) return;
        start += step;
    }
}

/* Integer circle extent at a scanline. With a radius <=255, the square fits in a word. */
static unsigned int EP_GFX(inset)(unsigned int r, unsigned int distance) {
    if (distance >= r) return 0;
    unsigned int dy = r - distance;
    unsigned int square = r*r - dy*dy, root = 0, bit = 0x4000u;
    while (bit) {
        if (square >= root + bit) { square -= root + bit; root = (root >> 1) + bit; }
        else root >>= 1;
        bit >>= 2;
    }
    return r - root;
}

/* Shape 0 uses opposite corners, shape 1 uses center and radius. Each border
 * pixel is emitted once, including when the requested operation is XOR. */
static void EP_GFX(shape)(int x, int y, int right, int bottom, int radius,
                          unsigned char color, unsigned char fill, unsigned char circle) {
    if (radius < 0 || radius > 255) return;
    if (circle) {
        if ((unsigned)x >= EP_GFX_WIDTH || (unsigned)y >= EP_GFX_HEIGHT) return;
        right = x + radius; bottom = y + radius; x -= radius; y -= radius;
    } else {
        if ((unsigned)x >= EP_GFX_WIDTH || (unsigned)y >= EP_GFX_HEIGHT ||
            (unsigned)right >= EP_GFX_WIDTH || (unsigned)bottom >= EP_GFX_HEIGHT) return;
        if (right < x || bottom < y) return;
        if (radius > (right-x)/2) radius = (right-x)/2;
        if (radius > (bottom-y)/2) radius = (bottom-y)/2;
    }
    for (int row = y < 0 ? 0 : y; row <= bottom && (unsigned)row < EP_GFX_HEIGHT; ++row) {
        unsigned int d = (unsigned int)(row - y < bottom - row ? row - y : bottom - row);
        int inset = (int)EP_GFX(inset)((unsigned)radius, d);
        int edge = inset + 1;
        if (!fill && d && d <= (unsigned)radius) {
            int adjacent = (int)EP_GFX(inset)((unsigned)radius, d - 1u);
            if (adjacent > edge) edge = adjacent;
        }
        for (int col = x + inset; col <= right - inset; ++col)
            if ((unsigned)col < EP_GFX_WIDTH &&
                (fill || !d || col < x + edge || col > right - edge))
                EP_GFX_PIXEL(col, row, color);
    }
}
#undef EP_GFX
#undef EP_GFX_WIDTH
#undef EP_GFX_HEIGHT
#undef EP_GFX_PIXEL
