/* CPS-2 tile and object layout from MAME 0.289 cps2.cpp and cps1_v.cpp.
 * Tile addressing and palette conversion follow the CPS-1 renderer. */
#include "machine.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(p[0] << 8 | p[1]);
}

static unsigned base(const Cps2Machine *s, unsigned reg, unsigned align)
{
    return ((unsigned)word(s->cps_a + reg) << 8 & 0x3ffff) & ~(align - 1);
}

int cps2_video_init(Cps2Machine *s, const RomSet *rom)
{
    const uint8_t *raw = rom_region(rom, "gfx", &s->tile_size);
    if (!raw || !s->tile_size || s->tile_size % 0x200000)
        return -1;
    s->tiles = malloc(s->tile_size);
    if (!s->tiles)
        return -1;
    /* Unshuffle each bank: the even 64-bit groups precede the odd groups. */
    for (size_t bank = 0; bank < s->tile_size; bank += 0x200000) {
        for (unsigned i = 0; i < 0x40000; ++i) {
            unsigned source = ((i << 1) & 0x3ffff) | (i >> 17);
            memcpy(s->tiles + bank + i * 8, raw + bank + source * 8, 8);
        }
    }
    return 0;
}

void cps2_palette_upload(Cps2Machine *s)
{
    unsigned first = base(s, 0x0a, 0x400), at = first;
    unsigned control = word(s->cps_b + 0x30);
    for (unsigned page = 0; page < 6; ++page) {
        if (control & (1u << page)) {
            for (unsigned i = 0; i < 512 && at + 1 < sizeof(s->graphics); ++i, at += 2)
                s->palette[page * 512 + i] = word(s->graphics + at);
        } else if (at != first) {
            at += 0x400;
        }
    }
}

static uint32_t rgb(uint16_t v)
{
    unsigned light = 15 + 2 * (v >> 12);
    return ((v >> 8 & 15) * 17 * light / 45) << 16 |
           ((v >> 4 & 15) * 17 * light / 45) << 8 |
           (v & 15) * 17 * light / 45;
}

/* A tile row's 8 pixels from its 4 plane bytes, a pen a byte (bit 7, or with
 * flip X bit 0, the first pixel); pen 15 (all clear) past the ROM's end. */
static const uint64_t CLEAR = 0x0f0f0f0f0f0f0f0full;
static uint64_t spread[2][256]; /* a plane byte's bits, one per byte: [0] bit 7 first, [1] bit 0 first */

static void make_spread(void)
{
    if (spread[0][1])
        return;
    for (unsigned v = 0; v < 256; ++v)
        for (unsigned x = 0; x < 8; ++x) {
            spread[0][v] |= (uint64_t)(v >> (7 - x) & 1) << (8 * x);
            spread[1][v] |= (uint64_t)(v >> x & 1) << (8 * x);
        }
}

static uint64_t tile_row(const Cps2Machine *s, size_t address, int flip)
{
    if (address + 4 > s->tile_size)
        return CLEAR;
    const uint8_t *p = s->tiles + address;
    const uint64_t *t = spread[flip];
    return t[p[0]] | t[p[1]] << 1 | t[p[2]] << 2 | t[p[3]] << 3;
}

/* 8 pixels of a scroll layer over the line: pens other than 15 drawn, and the
 * layer's coverage bit set under them. */
static void blend(uint16_t *pixels, uint8_t *coverage, uint64_t pens, unsigned palette, unsigned bit)
{
    if (pens == CLEAR)
        return;
    for (int i = 0; i < 8; ++i, pens >>= 8) {
        unsigned pen = pens & 15;
        if (pen != 15) {
            pixels[i] = (uint16_t)(palette + pen);
            coverage[i] |= bit;
        }
    }
}

/* A scroll layer's line, a tile at a time; pixels and coverage have room for a
 * tile on either side of the 384 shown. */
static void draw_layer(const Cps2Machine *s, unsigned layer, unsigned y, uint16_t *pixels,
                       uint8_t *coverage, unsigned bit)
{
    unsigned tile = 4u << layer, block = 256 / tile;
    unsigned mx = 64 + word(s->cps_a + 8 + layer * 4);
    unsigned my = (y + 16 + word(s->cps_a + 10 + layer * 4)) & (tile * 64 - 1);
    if (layer == 2 && (word(s->cps_a + 0x22) & 1)) {
        unsigned row = (y + 16 + word(s->cps_a + 0x20)) & 1023;
        unsigned address = base(s, 8, 0x800) + row * 2;
        if (address + 1 < sizeof(s->graphics))
            mx += word(s->graphics + address);
    }
    unsigned row = my / tile, pitch = layer == 3 ? 16 : 8, map = base(s, layer * 2, 0x4000);
    unsigned groups = tile / 8;
    for (int x = -(int)(mx & (tile - 1)), c = (int)(mx / tile); x < 384; x += (int)tile, ++c) {
        unsigned col = (unsigned)c & 63;
        unsigned index = (row & (block - 1)) + col * block + ((row & ~(block - 1)) << 6);
        unsigned address = map + index * 4;
        if (address + 3 >= sizeof(s->graphics))
            continue;
        unsigned code = word(s->graphics + address), attr = word(s->graphics + address + 2);
        unsigned py = my % tile;
        int flip = attr >> 5 & 1;
        if (attr & 0x40) py = tile - 1 - py;
        if (layer == 3) code &= 0x3fff;
        /* Scroll layers select the second 8 MiB bank through the CPS-B mapper. */
        size_t row_at = (0x800000 + code * tile * pitch) % s->tile_size + py * pitch;
        unsigned palette = layer * 512 + (attr & 31) * 16;
        if (layer == 1) {  /* an 8x8 tile is half of a 16-pixel row: the map column picks which */
            blend(pixels + x, coverage + x, tile_row(s, row_at + (col & 1) * 4, flip), palette, bit);
            continue;
        }
        for (unsigned i = 0; i < groups; ++i)
            blend(pixels + x + i * 8, coverage + x + i * 8,
                  tile_row(s, row_at + (flip ? groups - 1 - i : i) * 4, flip), palette, bit);
    }
}

/* The objects on each line of a render call, last entry first (the order they
 * are drawn in); filled and used within one call. */
static uint16_t line_objects[224][1024];
static unsigned line_object_count[224];

static void sort_objects(const Cps2Machine *s, unsigned first, unsigned end)
{
    const uint8_t *objects = s->latched_objects;
    unsigned count = 0;
    for (unsigned y = first; y < end; ++y)
        line_object_count[y] = 0;
    while (count < sizeof(s->latched_objects) && word(objects + count + 2) < 0x8000 &&
           word(objects + count + 6) < 0xff00)
        count += 8;
    while (count) {
        count -= 8;
        unsigned sy = word(objects + count + 2), attr = word(objects + count + 6);
        unsigned height = (1 + (attr >> 12)) * 16;
        unsigned top = (sy - ((attr & 0x80) ? 0 : word(s->output + 10))) & 1023;
        for (unsigned r = 0; r < height; ++r) {
            unsigned y = (top + r) & 1023;
            if (y >= first && y < end)
                line_objects[y][line_object_count[y]++] = (uint16_t)count;
        }
    }
}

/* Objects 16 pixels at a time; each pixel takes the first object over it
 * (coverage 8), drawn unless the priority mask leaves a layer above it. */
static void draw_objects(const Cps2Machine *s, unsigned y, uint8_t *coverage,
                         const unsigned masks[8], uint16_t *pixels)
{
    for (unsigned k = 0; k < line_object_count[y]; ++k) {
        const uint8_t *e = s->latched_objects + line_objects[y][k];
        unsigned x = word(e), sy = word(e + 2);
        unsigned code = word(e + 4) + ((sy & 0x6000) << 3);
        unsigned attr = word(e + 6), mask = masks[x >> 13];
        unsigned nx = 1 + (attr >> 8 & 15), ny = 1 + (attr >> 12);
        unsigned row = (y - sy + ((attr & 0x80) ? 0 : word(s->output + 10))) & 1023;
        if (attr & 0x40) row = ny * 16 - 1 - row;
        unsigned left = x - ((attr & 0x80) ? 0 : word(s->output + 8));
        int flip = attr >> 5 & 1;
        for (unsigned b = 0; b < nx; ++b) {
            unsigned start = (left + b * 16) & 1023;
            int at = (int)start;
            if (start >= 384) {
                if (start <= 1024 - 16)
                    continue;
                at -= 1024;  /* wraps in from the left */
            }
            unsigned t = flip ? nx - 1 - b : b;
            unsigned tile = attr & 0x60 ? code + t : (code & ~15u) + ((code + t) & 15);
            tile += row / 16 * 16;
            size_t row_at = tile * 128 % s->tile_size + (row & 15) * 8;
            uint64_t pens[2] = {tile_row(s, row_at + (flip ? 4 : 0), flip),
                                tile_row(s, row_at + (flip ? 0 : 4), flip)};
            if (pens[0] == CLEAR && pens[1] == CLEAR)
                continue;
            unsigned palette = (attr & 31) * 16;
            for (int i = 0; i < 16; ++i) {
                unsigned pen = pens[i >> 3] >> (8 * (i & 7)) & 15;
                if (pen == 15 || coverage[at + i] == 8)
                    continue;
                if (!(mask & (1u << coverage[at + i])))
                    pixels[at + i] = (uint16_t)(palette + pen);
                coverage[at + i] = 8;
            }
        }
    }
}

void cps2_video_render(Cps2Machine *s, unsigned end)
{
    static uint32_t colors[65536]; /* rgb() of every palette word */
    if (!colors[0xffff]) {
        for (unsigned i = 0; i < 65536; ++i)
            colors[i] = rgb((uint16_t)i);
        make_spread();
    }
    unsigned control = word(s->cps_b + 0x26), video = word(s->cps_a + 0x22);
    unsigned layers[3] = {0}, priorities[3] = {0}, count = 0;
    for (unsigned shift = 6; shift <= 12 && count < 3; shift += 2) {
        unsigned layer = control >> shift & 3;
        if (layer) {
            layers[count] = layer;
            priorities[count++] = s->priority >> (4 * layer) & 15;
        }
    }
    unsigned a = priorities[0], b = priorities[1], c = priorities[2];
    unsigned first = 0xaa & ~(a > b ? 0x88 : 0) & ~(a > c ? 0xa0 : 0);
    unsigned second = 0xcc & ~(b > c ? 0xc0 : 0);
    unsigned masks[8] = {0xff};
    for (unsigned i = 1; i < 8; ++i)
        masks[i] = (i <= a) && (i <= b) && (i <= c) ? 0xfe :
                   (i <= a ? first : 0) | (i <= b ? second : 0) | (i <= c ? 0xf0 : 0);

    if (s->rendered < end)
        sort_objects(s, s->rendered, end);
    for (; s->rendered < end; ++s->rendered) {
        unsigned y = s->rendered;
        enum { PAD = 32 };  /* a 32x32 tile or an object block past either edge */
        uint8_t coverage_line[PAD + 384 + PAD] = {0}, *coverage = coverage_line + PAD;
        uint16_t pixel_line[PAD + 384 + PAD], *pixels = pixel_line + PAD;
        for (unsigned x = 0; x < 384; ++x) pixels[x] = 0xbff;
        for (unsigned i = 0; i < count; ++i) {
            unsigned layer = layers[i];
            if (!(control & (1u << layer)) || (layer == 2 && !(video & 4)) ||
                (layer == 3 && !(video & 8)))
                continue;
            draw_layer(s, layer, y, pixels, coverage, 1u << i);
        }
        draw_objects(s, y, coverage, masks, pixels);
        for (unsigned x = 0; x < 384; ++x) {
            unsigned at = (video & 0x8000) ? (223 - y) * 384 + (383 - x) : y * 384 + x;
            s->frame[at] = colors[s->palette[pixels[x]]];
        }
    }
}
