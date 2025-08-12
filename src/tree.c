#include "tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BPLUS_ORDER 4

typedef struct BPlusNode {
    int is_leaf;
    int num_keys;
    char keys[BPLUS_ORDER][MAX_FILENAME];
    FileIndexEntry *values[BPLUS_ORDER];
    struct BPlusNode *children[BPLUS_ORDER+1];
    struct BPlusNode *next;
} BPlusNode;

typedef struct {
    BPlusNode *root;
} BPlusTree;

static BPlusNode* create_node(int is_leaf) {
    BPlusNode *node = calloc(1, sizeof(BPlusNode));
    node->is_leaf = is_leaf;
    return node;
}

void* tree_create(void) {
    BPlusTree *tree = calloc(1, sizeof(BPlusTree));
    tree->root = create_node(1);
    return tree;
}

static void free_node(BPlusNode *node) {
    if (!node) return;
    if (!node->is_leaf) {
        for (int i = 0; i <= node->num_keys; i++) {
            free_node(node->children[i]);
        }
    } else {
        for (int i = 0; i < node->num_keys; i++) {
            free(node->values[i]);
        }
    }
    free(node);
}

void tree_free(void *tree) {
    if (!tree) return;
    BPlusTree *t = (BPlusTree*)tree;
    free_node(t->root);
    free(t);
}

static void insert_in_leaf(BPlusNode *leaf, const FileIndexEntry *entry) {
    int i;
    for (i = 0; i < leaf->num_keys && strcmp(leaf->keys[i], entry->filename) < 0; i++);
    for (int j = leaf->num_keys; j > i; j--) {
        strcpy(leaf->keys[j], leaf->keys[j-1]);
        leaf->values[j] = leaf->values[j-1];
    }
    strcpy(leaf->keys[i], entry->filename);
    leaf->values[i] = malloc(sizeof(FileIndexEntry));
    memcpy(leaf->values[i], entry, sizeof(FileIndexEntry));
    leaf->num_keys++;
}

static void split_leaf(BPlusTree *tree, BPlusNode *leaf) {
    int mid = leaf->num_keys / 2;
    BPlusNode *new_leaf = create_node(1);
    new_leaf->num_keys = leaf->num_keys - mid;
    for (int i = 0; i < new_leaf->num_keys; i++) {
        strcpy(new_leaf->keys[i], leaf->keys[mid+i]);
        new_leaf->values[i] = leaf->values[mid+i];
    }
    leaf->num_keys = mid;
    new_leaf->next = leaf->next;
    leaf->next = new_leaf;

    BPlusNode *new_root = create_node(0);
    strcpy(new_root->keys[0], new_leaf->keys[0]);
    new_root->children[0] = leaf;
    new_root->children[1] = new_leaf;
    new_root->num_keys = 1;
    tree->root = new_root;
}

static void split_and_insert(BPlusTree *tree, BPlusNode *node, const FileIndexEntry *entry) {
    if (node->is_leaf) {
        insert_in_leaf(node, entry);
        if (node->num_keys == BPLUS_ORDER) split_leaf(tree, node);
    } else {
        int i;
        for (i = 0; i < node->num_keys && strcmp(entry->filename, node->keys[i]) >= 0; i++);
        split_and_insert(tree, node->children[i], entry);
    }
}

int tree_insert(void *tree, const FileIndexEntry *entry) {
    if (!tree || !entry) return -1;
    BPlusTree *t = (BPlusTree*)tree;
    split_and_insert(t, t->root, entry);
    return 0;
}

FileIndexEntry* tree_find(void *tree, const char *filename) {
    if (!tree || !filename) return NULL;
    BPlusTree *t = (BPlusTree*)tree;
    BPlusNode *node = t->root;
    while (!node->is_leaf) {
        int i;
        for (i = 0; i < node->num_keys && strcmp(filename, node->keys[i]) >= 0; i++);
        node = node->children[i];
    }
    for (int i = 0; i < node->num_keys; i++) if (strcmp(node->keys[i], filename) == 0) return node->values[i];
    return NULL;
}

int tree_remove(void *tree, const char *filename) {
    if (!tree || !filename) return -1;
    BPlusTree *t = (BPlusTree*)tree;
    BPlusNode *node = t->root;
    while (!node->is_leaf) {
        int i;
        for (i = 0; i < node->num_keys && strcmp(filename, node->keys[i]) >= 0; i++);
        node = node->children[i];
    }
    for (int i = 0; i < node->num_keys; i++) {
        if (strcmp(node->keys[i], filename) == 0) {
            free(node->values[i]);
            for (int j = i; j < node->num_keys-1; j++) {
                strcpy(node->keys[j], node->keys[j+1]);
                node->values[j] = node->values[j+1];
            }
            node->num_keys--;
            return 0;
        }
    }
    return -1;
}

void tree_list_print(void *tree) {
    if (!tree) return;
    BPlusTree *t = (BPlusTree*)tree;
    BPlusNode *node = t->root;
    while (!node->is_leaf) node = node->children[0];
    while (node) {
        for (int i = 0; i < node->num_keys; i++) printf("%s\n", node->keys[i]);
        node = node->next;
    }
}

static void collect_from_leaf(BPlusNode *leaf, FileIndexEntry **arr, size_t *len, size_t *cap) {
    for (int i = 0; i < leaf->num_keys; ++i) {
        if (*len + 1 > *cap) {
            *cap = (*cap == 0) ? 64 : (*cap * 2);
            *arr = realloc(*arr, (*cap) * sizeof(FileIndexEntry));
        }
        memcpy(&(*arr)[*len], leaf->values[i], sizeof(FileIndexEntry));
        (*len)++;
    }
}

void tree_collect_entries(void *tree_ptr, FileIndexEntry **out_arr, size_t *out_len, size_t *out_cap) {
    if (!tree_ptr) { *out_arr = NULL; *out_len = 0; *out_cap = 0; return; }
    BPlusTree *tree = (BPlusTree*)tree_ptr;
    BPlusNode *node = tree->root;
    if (!node) { *out_arr = NULL; *out_len = 0; *out_cap = 0; return; }
    while (!node->is_leaf) node = node->children[0];
    *out_arr = NULL; *out_len = 0; *out_cap = 0;
    while (node) { collect_from_leaf(node, out_arr, out_len, out_cap); node = node->next; }
}

size_t tree_count_entries(void *tree_ptr) {
    if (!tree_ptr) return 0;
    FileIndexEntry *arr = NULL; size_t len = 0, cap = 0;
    tree_collect_entries(tree_ptr, &arr, &len, &cap);
    free(arr);
    return len;
}