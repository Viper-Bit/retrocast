#include "antic.h"

static const uint8_t height[] = {1, 1, 8, 10, 8, 16, 8, 16, 8, 4, 4, 2, 1, 2, 1, 1};
static const uint8_t pixels[] = {0, 0, 8, 8, 8, 8, 16, 16, 32, 32, 16, 16, 16, 8, 8, 8};
static const uint8_t bits[] = {0, 0, 1, 1, 2, 2, 1, 1, 2, 1, 2, 1, 1, 2, 2, 1};

static uint16_t wrapped(uint16_t address, unsigned increment, unsigned mask) {
    return (uint16_t)((address & ~mask) | ((address + increment) & mask));
}

static uint8_t fetch(A52Antic *a, A52DmaRead read, void *bus, unsigned *clocks) {
    uint8_t value = read(bus, a->list);
    a->list = wrapped(a->list, 1, 0x3ff);
    ++*clocks;
    return value;
}

static uint16_t address(A52Antic *a, A52DmaRead read, void *bus, unsigned *clocks) {
    unsigned lo = fetch(a, read, bus, clocks);
    return (uint16_t)(lo | ((unsigned)fetch(a, read, bus, clocks) << 8));
}

static void instruction(A52Antic *a, A52DmaRead read, void *bus, unsigned *clocks) {
    a->instruction = fetch(a, read, bus, clocks);
    unsigned mode = a->instruction & 15;
    a->row = 0;
    a->remaining = height[mode];
    if (mode == 0) a->remaining = (uint8_t)(((a->instruction >> 4) & 7) + 1);
    if (mode == 1) {
        a->list = address(a, read, bus, clocks);
        a->waiting = a->instruction & 0x40;
    }
    if (mode >= 2 && (a->instruction & 0x40)) a->screen = address(a, read, bus, clocks);

    int scroll = mode >= 2 && (a->instruction & 0x20);
    unsigned vertical = a->reg[5] & 15;
    if (scroll && !a->scrolling) {
        /* ANTIC's four-bit row counter wraps if the starting row is past the end. */
        a->row = (uint8_t)vertical;
        a->remaining = (uint8_t)(((a->remaining + 15 - vertical) & 15) + 1);
    } else if (!scroll && a->scrolling) {
        a->remaining = (uint8_t)(vertical + 1);
    }
    a->scrolling = (uint8_t)scroll;
}

static uint8_t glyph(const A52Antic *a, A52DmaRead read, void *bus, unsigned mode, unsigned row, uint8_t ch) {
    if (mode == 5 || mode == 7) row >>= 1;
    if (mode <= 3) {
        int descender = (ch & 0x60) == 0x60;
        if (mode == 3 && descender && row < 2) return 0;
        if (!descender && (row == 8 || row == 9)) return 0;
    }
    row &= 7;
    if (a->reg[1] & 4) row ^= 7;
    unsigned base = (unsigned)a->reg[9] << 8;
    unsigned index_mask = mode < 6 ? 127 : 63;
    base &= ~(index_mask * 8 + 7);
    uint8_t value = read(bus, (uint16_t)(base + (ch & index_mask) * 8 + row));
    if (mode < 4 && (ch & 128)) {
        if (a->reg[1] & 1) value = 0;
        if (a->reg[1] & 2) value ^= 255;
    }
    return value;
}

static unsigned player_dma(const A52Antic *a, A52Gtia *g, unsigned line, A52DmaRead read,
                           void *bus, uint8_t triggers) {
    unsigned single = (a->reg[0] & 16) != 0;
    unsigned block = single ? 256 : 128;
    unsigned base = ((unsigned)a->reg[7] << 8) & ~(block * 8 - 1);
    unsigned offset = (line >> !single) & (block - 1);
    unsigned mask = 0, clocks = 0;
    uint8_t data[5] = {0};
    if (a->reg[0] & 8) {
        for (unsigned i = 0; i < 4; ++i) {
            data[i] = read(bus, (uint16_t)(base + (4 + i) * block + offset));
            if (g->reg[0x1d] & 2) mask |= 1u << i;
        }
        clocks += 4;
    }
    if (a->reg[0] & 12) {
        data[4] = read(bus, (uint16_t)(base + 3 * block + offset));
        if (g->reg[0x1d] & 1) mask |= 16;
        ++clocks;
    }
    a52_gtia_latch(g, data, mask, !(line & 1), triggers);
    return clocks;
}

static void signal(A52Antic *a, uint8_t event, uint8_t *nmi) {
    a->status = event;
    if (a->reg[14] & event) *nmi = 1;
}

static uint8_t pixel_color(const A52Gtia *g, unsigned mode, unsigned pixel, unsigned ch,
                           int hires, unsigned special, unsigned *field) {
    unsigned bg = g->reg[0x1a] & 0xfe;
    if (special) {
        if (special == 1) return (uint8_t)((bg & 0xf0) | pixel);
        if (special == 3) return (uint8_t)((pixel << 4) | (pixel ? bg & 15 : 0));
        if (pixel < 4) return g->reg[0x12 + pixel] & 0xfe;
        if ((pixel & 7) < 4) return (uint8_t)bg;
        *field = (pixel & 3) + 1;
        return g->reg[0x15 + *field] & 0xfe;
    }
    if (hires) {
        *field = pixel ? 3 : A52_UNLIT_PF2;
        unsigned high = g->reg[0x18];
        return (uint8_t)(pixel ? ((high & 0xf0) | (g->reg[0x17] & 14)) : high & 0xfe);
    }
    if (!pixel) return (uint8_t)bg;
    if (mode == 6 || mode == 7) *field = (ch >> 6) + 1;
    else if ((mode == 4 || mode == 5) && pixel == 3 && (ch & 128)) *field = 4;
    else *field = pixel;
    return g->reg[0x15 + *field] & 0xfe;
}

void a52_antic_dma(const A52Antic *a, unsigned line, A52DmaRead peek, void *bus, uint8_t steal[A52_CYCLES]) {
    for (unsigned c = 0; c < A52_CYCLES; ++c) steal[c] = 0;
    if (line >= A52_FIRST_LINE && line < A52_FIRST_LINE + A52_HEIGHT) {
        const int first = line == A52_FIRST_LINE; /* a52_antic_line starts the frame's list here */
        const unsigned remaining = first ? 0 : a->remaining, waiting = first ? 0 : a->waiting;
        if (a->reg[0] & 12) steal[0] = 1;                                     /* missiles */
        if (a->reg[0] & 8) steal[2] = steal[3] = steal[4] = steal[5] = 1;     /* players */
        const int dma = (a->reg[0] & 32) != 0, new_mode = dma && !remaining && !waiting;
        const uint8_t ins = new_mode ? peek(bus, a->list) : a->instruction;
        const unsigned mode = dma && (new_mode || !waiting) ? ins & 15u : 0;
        if (new_mode) {
            steal[1] = 1;
            if (mode == 1 || (mode >= 2 && (ins & 0x40))) steal[6] = steal[7] = 1;
        } else if (mode == 1 && remaining) {
            steal[6] = steal[7] = 1;
        }
        unsigned width = a->reg[0] & 3;
        if (mode >= 2 && width) {
            const int scroll = (ins & 16) != 0;
            if (scroll && width < 3) ++width; /* the fetch window widens */
            static const uint8_t window[] = {0, 64, 80, 96}, names[] = {0, 26, 18, 10}, mapped[] = {0, 28, 20, 12};
            const unsigned rate = mode <= 5 || mode >= 13 ? 2 : mode <= 7 || mode >= 10 ? 4 : 8;
            const unsigned delay = scroll ? (a->reg[4] & 14) / 2 : 0, character = mode <= 7;
            const unsigned start = (character ? names[width] : mapped[width]) + delay;
            for (unsigned c = start; c < start + window[width]; c += rate) {
                if (new_mode && c <= 105) steal[c] = 1;                        /* names, or the bitmap */
                if (character && c + 3 <= 105) steal[c + 3] = 1;               /* the characters' data, every line */
            }
        }
    }
    int pending = 0; /* a refresh waiting for a free cycle */
    for (unsigned c = 25, refresh = 0; c < A52_CYCLES; ++c) {
        const int slot = refresh < 9 && c == 25 + 4 * refresh;
        if (slot) ++refresh;
        if (steal[c]) {
            if (slot) pending = 1; /* a second blocked one in a row is dropped */
            continue;
        }
        if (slot || pending) {
            steal[c] = 1;
            if (!slot) pending = 0;
        }
    }
}

unsigned a52_antic_line(A52Antic *a, A52Gtia *g, unsigned line, A52DmaRead read,
                        void *bus, uint8_t triggers, uint8_t *nmi) {
    unsigned clocks = 9; /* DRAM refresh. */
    a->row_on = 0;
    if (line == 248) signal(a, 0x40, nmi);
    if (line < A52_FIRST_LINE || line >= A52_FIRST_LINE + A52_HEIGHT) return clocks;
    if (line == A52_FIRST_LINE) {
        a->remaining = a->waiting = a->scrolling = 0;
    }
    clocks += player_dma(a, g, line, read, bus, triggers);
    int dma = (a->reg[0] & 32) != 0;
    int new_mode = dma && !a->remaining && !a->waiting;
    if (new_mode) instruction(a, read, bus, &clocks);
    if (a->waiting && (a->instruction & 128)) signal(a, 0x80, nmi);
    unsigned mode = dma && !a->waiting ? a->instruction & 15 : 0;
    if (mode == 1 && !new_mode && a->remaining)
        a->list = address(a, read, bus, &clocks);
    unsigned width = a->reg[0] & 3;
    unsigned visible = width ? 256 + (width - 1) * 64 : 0;
    unsigned shift = (a->instruction & 16) ? 2 * (a->reg[4] & 15) : 0;
    unsigned span = visible && (a->instruction & 16) && width < 3 ? visible + 64 : visible;
    unsigned count = mode >= 2 ? span / pixels[mode] : 0;
    if (count) {
        if (new_mode) {
            for (unsigned i = 0; i < count; ++i)
                a->data[i] = read(bus, wrapped(a->screen, i, 0xfff));
            clocks += count;
        }
        if (mode < 8) clocks += count; /* the font bytes: fetched at their cycles (a52_antic_fetch) */
    }
    /* the pixels are drawn as the beam goes (a52_antic_draw) */
    a->row_on = 1, a->row_mode = (uint8_t)mode, a->row_count = (uint8_t)count, a->row_y = (uint8_t)(line - A52_FIRST_LINE);
    a->row_visible = visible, a->drawn = 0;
    a->row_start = (A52_WIDTH - visible) / 2 + shift - (span - visible) / 2; /* the first cell, or before the left edge */
    a->row_font_row = a->row, a->row_glyphs = 0;
    if (mode >= 2 && mode <= 7) {  /* where the font bytes come: as a52_antic_dma has the names, 3 cycles on */
        static const uint8_t names[] = {0, 26, 18, 10};
        const unsigned wide = (a->instruction & 16) && width < 3 ? width + 1 : width;
        a->row_rate = mode <= 5 ? 2 : 4;
        a->row_fetch = names[wide] + ((a->instruction & 16) ? (a->reg[4] & 14) / 2 : 0) + 3;
    } else {
        a->row_glyphs = (uint8_t)count; /* bitmaps: nothing to fetch */
    }
    if (dma && a->remaining && !a->waiting) {
        a->row = (uint8_t)((a->row + 1) & 15);
        if (--a->remaining == 0) {
            if (mode >= 2) a->screen = wrapped(a->screen, count, 0xfff);
            if (a->instruction & 128) signal(a, 0x80, nmi);
        }
    }
    return clocks;
}

void a52_antic_fetch(A52Antic *a, A52DmaRead read, void *bus, unsigned cycle) {
    if (!a->row_on) return;
    for (; a->row_glyphs < a->row_count && a->row_fetch + a->row_glyphs * a->row_rate < cycle; ++a->row_glyphs)
        a->letters[a->row_glyphs] = glyph(a, read, bus, a->row_mode, a->row_font_row, a->data[a->row_glyphs]);
}

void a52_antic_draw(A52Antic *a, A52Gtia *g, A52DmaRead read, void *bus, unsigned to) {
    if (!a->row_on || to <= a->drawn) return;
    if (to > A52_WIDTH) to = A52_WIDTH;
    a52_antic_fetch(a, read, bus, to >= A52_WIDTH ? ~0u : 16 + (to + 3) / 4); /* the bytes the beam has reached */
    const unsigned mode = a->row_mode, count = a->row_count, visible = a->row_visible, start = a->row_start;
    const uint8_t *letters = a->letters;
    int hires = mode == 2 || mode == 3 || mode == 15;
    unsigned special = hires ? g->reg[0x1b] >> 6 : 0;
    unsigned bit_count = special ? 4 : bits[mode];
    unsigned left = (A52_WIDTH - visible) / 2;
    uint8_t objects[A52_WIDTH / 2];
    a52_gtia_objects(g, objects);
    uint8_t *out = a->frame[a->row_y];
    uint8_t back = g->reg[0x1a] & 0xfe, color = back;
    unsigned field = 0, last = ~0u;
    int hires_on = 0;
    unsigned dots = mode >= 2 ? pixels[mode] * bit_count / 8 : 1; /* a cell: the dots of one color */
    for (unsigned x = a->drawn; x < to; ++x) {
        if (count && x >= left && x < left + visible && (int)(x - start) >= 0) {
            unsigned cell = (x - start) / dots;
            if (cell != last) {
                last = cell;
                field = 0;
                unsigned i = cell * bit_count / 8, group = cell % (8 / bit_count);
                unsigned data = mode < 8 ? letters[i] : a->data[i];
                unsigned pixel = (data >> (8 - bit_count * (group + 1))) & ((1u << bit_count) - 1);
                color = pixel_color(g, mode, pixel, a->data[i], hires, special, &field);
                hires_on = pixel && hires && !special;
            }
        } else if (last != ~0u || color != back) {
            last = ~0u;
            field = 0;
            color = back;
            hires_on = 0;
        }
        /* The left edge of a 384-pixel playfield is color clock $20. */
        out[x] = objects[x / 2] ? a52_gtia_pixel(g, objects[x / 2], field, color, hires_on) : color;
    }
    a->drawn = to;
}
