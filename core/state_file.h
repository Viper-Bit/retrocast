/* A save state's file: a checked header, then the machine's struct
 * (docs/architecture.md, "Save states"). The caller clears what a state does
 * not keep (pointers) and checks the values it loads. */
#ifndef CORE_STATE_FILE_H
#define CORE_STATE_FILE_H

#include <stddef.h>
#include <stdint.h>

/* magic: 8 bytes, the system and the version. game: the game's hash. 0, or
 * -1; a failed save keeps the old file. */
int state_file_save(const char *path, const char *magic, uint32_t game, const void *data, size_t size);
/* 0, or -1 with why in err; data may then be partly written. */
int state_file_load(const char *path, const char *magic, uint32_t game, void *data, size_t size,
                    char *err, size_t errlen);

#endif
