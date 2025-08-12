#include "filesystem.h"
#include "utils.h"
#include "compression.h"
#include "tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BACKING_STORE ".battlefs_data"
#define MAGIC "BFS1"

typedef struct {
    char magic[4];
    int version;
    int file_count;
} FSHeader;

static uint64_t read_u64(FILE *f) {
    uint64_t v = 0;
    fread(&v, sizeof(uint64_t), 1, f);
    return v;
}
static void write_u64(FILE *f, uint64_t v) {
    fwrite(&v, sizeof(uint64_t), 1, f);
}

BattleFS* fs_init(void) {
    BattleFS *fs = calloc(1, sizeof(BattleFS));
    if (!fs) return NULL;
    fs->index = NULL;
    fs->backing_file = NULL;
    printf("[fs] Inicializado BattleFS en memoria\n");
    return fs;
}

int fs_create(BattleFS *fs, const char *host_filename) {
    if (!fs || !host_filename) return -1;
    size_t in_size = 0;
    unsigned char *in_buf = read_file_into_buffer(host_filename, &in_size);
    if (!in_buf) {
        printf("[fs] Error: no se pudo abrir %s\n", host_filename);
        return -1;
    }

    size_t comp_size = 0;
    unsigned char *comp = lzw_compress(in_buf, in_size, &comp_size);
    free(in_buf);
    if (!comp) {
        printf("[fs] Error: compresión fallida\n");
        return -1;
    }

    FILE *f = fopen(BACKING_STORE, "ab");
    if (!f) {
        printf("[fs] Error: no se pudo abrir backing store %s\n", BACKING_STORE);
        free(comp);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    long offset = ftell(f);
    fwrite(comp, 1, comp_size, f);
    fclose(f);

    FileIndexEntry entry;
    memset(&entry, 0, sizeof(entry));
    strncpy(entry.filename, host_filename, MAX_FILENAME-1);
    entry.offset = offset;
    entry.size = comp_size;

    if (fs->index == NULL) fs->index = tree_create();
    tree_insert(fs->index, &entry);

    free(comp);
    printf("[fs] Archivo '%s' comprimido y almacenado (offset=%ld size=%zu)\n", host_filename, offset, comp_size);
    return 0;
}

int fs_read(BattleFS *fs, const char *filename) {
    if (!fs || !filename) return -1;
    if (!fs->index) { printf("[fs] Índice vacío\n"); return -1; }
    FileIndexEntry *entry = tree_find(fs->index, filename);
    if (!entry) { printf("[fs] Archivo no encontrado: %s\n", filename); return -1; }

    FILE *f = fopen(BACKING_STORE, "rb");
    if (!f) { printf("[fs] Error: no se pudo abrir backing store\n"); return -1; }
    fseek(f, entry->offset, SEEK_SET);
    unsigned char *comp = malloc(entry->size);
    fread(comp, 1, entry->size, f);
    fclose(f);

    size_t out_size = 0;
    unsigned char *out = lzw_decompress(comp, entry->size, &out_size);
    free(comp);
    if (!out) { printf("[fs] Error: descompresión fallida\n"); return -1; }

    fwrite(out, 1, out_size, stdout);
    printf("\n");
    free(out);
    return 0;
}

int fs_delete(BattleFS *fs, const char *filename) {
    if (!fs || !filename) return -1;
    if (!fs->index) return -1;
    if (tree_remove(fs->index, filename) == 0) {
        printf("[fs] Archivo '%s' eliminado del índice (datos no liberados físicamente)\n", filename);
        return 0;
    }
    return -1;
}

int fs_list(BattleFS *fs) {
    if (!fs) return -1;
    if (!fs->index) { printf("[fs] Índice vacío\n"); return 0; }
    tree_list_print(fs->index);
    return 0;
}

int fs_save(BattleFS *fs, const char *out_filename) {
    if (!fs || !out_filename) return -1;
    if (!fs->index) return -1;

    FileIndexEntry *entries = NULL;
    size_t entries_len = 0, entries_cap = 0;
    tree_collect_entries(fs->index, &entries, &entries_len, &entries_cap);

    FILE *out = fopen(out_filename, "wb");
    if (!out) { free(entries); return -1; }

    fwrite(MAGIC, 1, 4, out);
    int version = 1;
    fwrite(&version, sizeof(int), 1, out);
    long pos_count = ftell(out);
    int placeholder_n = 0;
    fwrite(&placeholder_n, sizeof(int), 1, out);

    uint64_t data_offset = 0;
    for (size_t i = 0; i < entries_len; ++i) {
        char namebuf[MAX_FILENAME] = {0};
        strncpy(namebuf, entries[i].filename, MAX_FILENAME-1);
        fwrite(namebuf, 1, MAX_FILENAME, out);
        write_u64(out, (uint64_t)entries[i].size);
        write_u64(out, (uint64_t)data_offset);
        data_offset += (uint64_t)entries[i].size;
    }

    FILE *back = fopen(BACKING_STORE, "rb");
    if (!back) {
        free(entries); fclose(out); return -1;
    }
    unsigned char *buf = malloc(64*1024);
    for (size_t i = 0; i < entries_len; ++i) {
        if (fseek(back, entries[i].offset, SEEK_SET) != 0) { free(buf); free(entries); fclose(back); fclose(out); return -1; }
        size_t remain = entries[i].size;
        while (remain > 0) {
            size_t r = (remain > 64*1024) ? 64*1024 : remain;
            size_t got = fread(buf, 1, r, back);
            if (got == 0) break;
            fwrite(buf, 1, got, out);
            remain -= got;
        }
    }
    free(buf);
    fclose(back);

    long pos_end = ftell(out);
    fseek(out, pos_count, SEEK_SET);
    int n = (int)entries_len;
    fwrite(&n, sizeof(int), 1, out);
    fseek(out, pos_end, SEEK_SET);
    fclose(out);
    free(entries);
    printf("[fs] Sistema guardado (índice+datos) en %s\n", out_filename);
    return 0;
}

BattleFS* fs_load(const char *in_filename) {
    if (!in_filename) return NULL;
    FILE *in = fopen(in_filename, "rb");
    if (!in) return NULL;

    char magic[4];
    fread(magic, 1, 4, in);
    if (memcmp(magic, MAGIC, 4) != 0) { fclose(in); printf("[fs] Archivo no válido\n"); return NULL; }

    int version = 0;
    fread(&version, sizeof(int), 1, in);
    int n = 0;
    fread(&n, sizeof(int), 1, in);

    BattleFS *fs = fs_init();
    fs->index = tree_create();

    FILE *back = fopen(BACKING_STORE, "wb");
    if (!back) { fclose(in); fs_free(fs); return NULL; }

    for (int i = 0; i < n; ++i) {
        char namebuf[MAX_FILENAME];
        fread(namebuf, 1, MAX_FILENAME, in);
        uint64_t sz = read_u64(in);
        uint64_t rel_off = read_u64(in);

        unsigned char *buf = malloc((size_t)sz);
        if (!buf) { fclose(in); fclose(back); fs_free(fs); return NULL; }
        size_t got = fread(buf, 1, (size_t)sz, in);
        if (got != sz) { free(buf); fclose(in); fclose(back); fs_free(fs); return NULL; }

        long back_off = ftell(back);
        fwrite(buf, 1, got, back);
        free(buf);

        FileIndexEntry e;
        memset(&e, 0, sizeof(e));
        strncpy(e.filename, namebuf, MAX_FILENAME-1);
        e.offset = back_off;
        e.size = (size_t)sz;
        tree_insert(fs->index, &e);
    }

    fclose(back);
    fclose(in);
    printf("[fs] Sistema cargado desde %s (entradas=%ld)\n", in_filename, (long)tree_count_entries(fs->index));
    return fs;
}

void fs_free(BattleFS *fs) {
    if (!fs) return;
    if (fs->index) tree_free(fs->index);
    if (fs->backing_file) free(fs->backing_file);
    free(fs);
}