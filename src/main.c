#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <dirent.h>
#include "filesystem.h"
#include "tree.h"

#define CMD_BUFSZ 512
#define MAX_FILES 10

static long get_file_size(const char *filename) {
    struct stat st;
    if (stat(filename, &st) != 0) return -1;
    return st.st_size;
}

int main(void) {
    BattleFS *fs = fs_init();
    fs->index = tree_create();

    char line[CMD_BUFSZ];
    printf("BattleFS> ");
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) { printf("BattleFS> "); continue; }

        char *tok = strtok(line, " \t");
        if (!tok) { printf("BattleFS> "); continue; }

        if (strcmp(tok, "bulkload") == 0) {
            char *dirpath = strtok(NULL, " \t");
            if (!dirpath) {
                printf("Uso: bulkload <directorio>\n");
            } else {
                DIR *d = opendir(dirpath);
                if (!d) {
                    perror("opendir");
                    continue;
                }
                struct dirent *ent;
                int count = 0;
                long total_in_size = 0;
                clock_t start = clock();
                while ((ent = readdir(d)) != NULL && count < MAX_FILES) {
                    if (ent->d_type == DT_REG) {
                        char filepath[1024];
                        snprintf(filepath, sizeof(filepath), "%s/%s", dirpath, ent->d_name);
                        long fsz = get_file_size(filepath);
                        if (fsz > 0) total_in_size += fsz;
                        fs_create(fs, filepath);
                        count++;
                    }
                }
                closedir(d);
                clock_t end = clock();
                double elapsed = (double)(end - start) / CLOCKS_PER_SEC;

                long final_size = get_file_size(".battlefs_data");
                double ratio = (total_in_size > 0) ? ((double)final_size / total_in_size) * 100.0 : 0.0;

                printf("--- Resumen de métricas ---\n");
                printf("Archivos procesados: %d\n", count);
                printf("Tamaño total original: %ld bytes\n", total_in_size);
                printf("Tamaño final: %ld bytes\n", final_size);
                printf("Compresión promedio: %.2f%%\n", ratio);
                printf("Tiempo total: %.2f segundos\n", elapsed);
            }
        }
        else if (strcmp(tok, "exit") == 0 || strcmp(tok, "quit") == 0) {
            break;
        }
        else {
            printf("Comando desconocido: %s\n", tok);
            printf("Comandos: bulkload, exit\n");
        }
        printf("BattleFS> ");
    }

    if (fs) {
        tree_free(fs->index);
        fs_free(fs);
    }
    return 0;
}