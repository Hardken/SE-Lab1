#ifndef TREE_H
#define TREE_H

#include "filesystem.h"
#include <stdio.h>

void* tree_create(void);
void tree_free(void *tree);
int tree_insert(void *tree, const FileIndexEntry *entry);
int tree_remove(void *tree, const char *filename);
FileIndexEntry* tree_find(void *tree, const char *filename);
void tree_list_print(void *tree);
void tree_collect_entries(void *tree, FileIndexEntry **out_arr, size_t *out_len, size_t *out_cap);
size_t tree_count_entries(void *tree);

#endif // TREE_H