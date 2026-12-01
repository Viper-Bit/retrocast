/* The cartridge boards, as MAME's a78_rom slot describes them. */
#include "cart.h"
#include <string.h>

int a78_cart_init(A78Cart *cart, const uint8_t *rom, size_t size, A78CartType type, unsigned ram_mask) {
    if (!cart || !rom || !size) return -1;
    size_t banks = size / 0x4000;
    switch (type) {
    case A78_LINEAR: if (size > 0xc000) return -1; break;
    case A78_SUPERGAME:
        if (size % 0x4000 || banks < 2 || banks > 256 || (banks & (banks - 1))) return -1;
        break;
    case A78_SUPERGAME9: if (size != 9 * 0x4000) return -1; break;
    case A78_ABSOLUTE: if (size != 0x10000) return -1; break;
    case A78_ACTIVISION: if (size != 0x20000) return -1; break;
    default: return -1;
    }
    memset(cart, 0, sizeof *cart);
    cart->rom = rom;
    cart->size = size;
    cart->type = type;
    cart->ram_mask = (uint16_t)ram_mask;
    /* The fixed half with the vectors: at $1C000 as MAME's dumps have it, else at $1E000. */
    if (type == A78_ACTIVISION && rom[0x1dffd] < 0x40) cart->swap = 0x2000;
    return 0;
}

static int in_ram(const A78Cart *cart, uint16_t address) {
    return cart->ram_mask && address >= 0x4000 && address < 0x8000;
}

/* Where address is in the ROM with bank selected, or -1. */
static long rom_offset(const A78Cart *cart, unsigned bank, uint16_t address) {
    unsigned banks = (unsigned)(cart->size / 0x4000), offset = address & 0x3fff;
    unsigned window = address >> 14; /* 1 = $4000, 2 = $8000, 3 = $C000 */
    if (!window) return -1;
    switch (cart->type) {
    case A78_LINEAR: {
        size_t base = 0x10000 - cart->size;
        return address < base ? -1 : (long)(address - base);
    }
    case A78_SUPERGAME:
        return (long)((window == 1 ? banks - 2 : window == 2 ? bank : banks - 1) * 0x4000 + offset);
    case A78_SUPERGAME9:
        return (long)((window == 1 ? 0 : window == 2 ? bank + 1 : 8) * 0x4000 + offset);
    case A78_ABSOLUTE:
        return (long)((window == 1 ? bank : window) * 0x4000 + offset);
    default: {
        static const unsigned fixed[] = {0x1a000, 0x18000, 0x1e000, 0, 0, 0x1c000};
        unsigned half = (address - 0x4000u) >> 13;
        unsigned at = half == 3 ? bank * 0x4000 : half == 4 ? bank * 0x4000 + 0x2000 : fixed[half];
        return (long)((at ^ cart->swap) + (address & 0x1fff));
    }
    }
}

const uint8_t *a78_cart_page(const A78Cart *cart, uint16_t address) {
    if (in_ram(cart, address)) return cart->ram_mask == A78_RAM_16K ? cart->ram + (address & 0x3800) : NULL;
    long at = rom_offset(cart, cart->bank, address), last = rom_offset(cart, cart->bank, address | 0x7ff);
    return at >= 0 && last == at + 0x7ff ? cart->rom + at : NULL;
}

uint8_t a78_cart_read(const A78Cart *cart, uint16_t address) {
    if (in_ram(cart, address)) return cart->ram[address & cart->ram_mask];
    long at = rom_offset(cart, cart->bank, address);
    return at < 0 ? 0xff : cart->rom[at];
}

void a78_cart_write(A78Cart *cart, uint16_t address, uint8_t value) {
    if (in_ram(cart, address)) cart->ram[address & cart->ram_mask] = value;
    else if (cart->type == A78_SUPERGAME && address >= 0x8000 && address < 0xc000)
        cart->bank = value & (unsigned)(cart->size / 0x4000 - 1);
    else if (cart->type == A78_SUPERGAME9 && address >= 0x8000 && address < 0xc000)
        cart->bank = value & 7;
    else if (cart->type == A78_ABSOLUTE && address == 0x8000 && (value == 1 || value == 2))
        cart->bank = value - 1u;
    else if (cart->type == A78_ACTIVISION && (address & 0xfff8) == 0xff80)
        cart->bank = address & 7;
}

int a78_code_banked(const A78Cart *cart, uint16_t address) {
    switch (cart->type) {
    case A78_SUPERGAME: case A78_SUPERGAME9: return address >= 0x8000 && address < 0xc000;
    case A78_ABSOLUTE: return address >= 0x4000 && address < 0x8000;
    case A78_ACTIVISION: return address >= 0xa000 && address < 0xe000;
    default: return 0;
    }
}

unsigned a78_code_bank(const A78Cart *cart, uint16_t address) {
    return a78_code_banked(cart, address) ? cart->bank : 0;
}

unsigned a78_code_banks(const A78Cart *cart) {
    switch (cart->type) {
    case A78_SUPERGAME: return (unsigned)(cart->size / 0x4000);
    case A78_SUPERGAME9: case A78_ACTIVISION: return 8;
    case A78_ABSOLUTE: return 2;
    default: return 1;
    }
}

int a78_code_byte(const A78Cart *cart, unsigned bank, uint16_t address) {
    if (bank >= a78_code_banks(cart) || (bank && !a78_code_banked(cart, address)) ||
        in_ram(cart, address)) return -1;
    long at = rom_offset(cart, bank, address);
    return at < 0 ? -1 : cart->rom[at];
}
