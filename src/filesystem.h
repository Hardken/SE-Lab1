#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stddef.h>

#define MAX_FILENAME 256

typedef struct FileIndexEntry {
    char filename[MAX_FILENAME];
    long offset;    // posición en el archivo de backing store
    size_t size;    // tamaño comprimido
} FileIndexEntry;

typedef struct BattleFS {
    void *index; // puntero opaco al B+ tree
    char *backing_file;
} BattleFS;

BattleFS* fs_init(void);
int fs_create(BattleFS *fs, const char *host_filename);
int fs_read(BattleFS *fs, const char *filename);
int fs_delete(BattleFS *fs, const char *filename);
int fs_list(BattleFS *fs);
int fs_save(BattleFS *fs, const char *out_filename);
BattleFS* fs_load(const char *in_filename);
void fs_free(BattleFS *fs);

#endif // FILESYSTEM_H