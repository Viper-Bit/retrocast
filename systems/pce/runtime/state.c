/* Save states: a header, then the machine struct with its pointers cleared
 * (docs/architecture.md, "Save states"). Taken between frames. */
#include "pce.h"

#include "zip.h"  /* zip_crc32 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef struct {
    char magic[8];
    uint32_t size, game, crc;  /* of the struct, the ROM's crc, the struct's crc */
} StateHeader;

static const char MAGIC[8] = {'P', 'C', 'E', 'S', 'T', 'A', 'T', '1'};

/* What a state does not keep: where things are, and the program's own counts. */
static void clear(Pce *m) {
    memset((void *)m->cpu.read_map, 0, sizeof m->cpu.read_map);
    memset(m->cpu.write_map, 0, sizeof m->cpu.write_map);
    m->cpu.bus = NULL;
    m->rom = m->misses = NULL;
    m->recomp_on = 0;
    m->cycles_native = m->cycles_interp = 0;
}

/* The fields used as indexes, counts or times hold values the machine can have. */
static int sane(const Pce *m) {
    const PceVideo *v = &m->video;
    for (int i = 0; i < 6; i++)
        if (m->psg.ch[i].index > 31) return 0;
    return m->cpu.fast <= 1 && m->cpu.step[0] == 12 && m->cpu.step[1] == 3 && v->ar < 32 && v->vce_addr < 512 &&
           v->width >= 8 && v->width <= PCE_MAX_WIDTH && m->psg.clocks < PSG_CLOCKS_PER_SAMPLE && m->psg_rest < 6 &&
           m->audio_count <= PCE_AUDIO_MAX && m->tap <= 6 && m->line >= 0 && m->line < PCE_LINES &&
           m->point >= 0 && m->point <= 2 && m->line_end >= m->clock && m->line_end - m->clock <= PCE_LINE_CLOCKS &&
           m->timer_clock < 3072 && m->budget == m->cpu.wait && m->budget >= 0 && m->budget <= 3072 * 128;
}

int pce_state_save(const Pce *m, const char *path) {
    Pce *copy = malloc(sizeof *copy);
    size_t length = strlen(path) + 32;
    char *temp = malloc(length);
    if (!copy || !temp) {
        free(copy);
        free(temp);
        return -1;
    }
    memcpy(copy, m, sizeof *copy);
    clear(copy);
    StateHeader h = {{0}, sizeof *copy, m->crc, zip_crc32((const uint8_t *)copy, sizeof *copy)};
    memcpy(h.magic, MAGIC, sizeof h.magic);
#ifdef _WIN32
    unsigned long pid = GetCurrentProcessId();
#else
    unsigned long pid = (unsigned long)getpid();
#endif
    snprintf(temp, length, "%s.%lu.tmp", path, pid);
    FILE *f = fopen(temp, "wb");
    int bad = !f;
    if (f) {  /* written beside it, then moved over it: a failed save keeps the old state */
        bad = fwrite(&h, sizeof h, 1, f) != 1 || fwrite(copy, sizeof *copy, 1, f) != 1;
        bad |= fclose(f) != 0;
#ifdef _WIN32
        if (!bad) bad = !MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING);
#else
        if (!bad) bad = rename(temp, path) != 0;
#endif
        if (bad) remove(temp);
    }
    free(temp);
    free(copy);
    return bad ? -1 : 0;
}

int pce_state_load(Pce *m, const char *path, char *err, size_t errlen) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(err, errlen, "no state file");
        return -1;
    }
    Pce *copy = malloc(sizeof *copy);
    StateHeader h;
    const char *why = NULL;
    if (!copy) why = "out of memory";
    else if (fread(&h, sizeof h, 1, f) != 1 || memcmp(h.magic, MAGIC, sizeof MAGIC)) why = "not a PC Engine state";
    else if (h.game != m->crc) why = "a state of another game";
    else if (h.size != sizeof *copy) why = "a state of another version";
    else if (fread(copy, sizeof *copy, 1, f) != 1 || fgetc(f) != EOF || h.crc != zip_crc32((const uint8_t *)copy, sizeof *copy) ||
             copy->crc != m->crc || copy->rom_size != m->rom_size || copy->populous != m->populous ||
             (m->sf2 ? copy->sf2 < 1 || copy->sf2 > 4 : copy->sf2 != 0) || !sane(copy))
        why = "damaged";
    fclose(f);
    if (why) {
        snprintf(err, errlen, "%s", why);
        free(copy);
        return -1;
    }
    copy->rom = m->rom;
    copy->misses = m->misses;
    copy->recomp_on = m->recomp_on;
    copy->cycles_native = m->cycles_native;
    copy->cycles_interp = m->cycles_interp;
    copy->japan = m->japan;  /* settings, not the machine's state */
    copy->six = m->six;
    memcpy(m, copy, sizeof *m);
    free(copy);
    pce_map(m);
    return 0;
}
