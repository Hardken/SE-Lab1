#include "compression.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int16_t prefix;
    unsigned char suffix;
} DictEntry;

unsigned char* lzw_compress(const unsigned char *input, size_t input_size, size_t *out_size) {
    if (!input || input_size == 0) { *out_size = 0; return NULL; }
    size_t dict_cap = 65536;
    DictEntry *dict = malloc(dict_cap * sizeof(DictEntry));
    if (!dict) return NULL;
    for (int i = 0; i < 256; ++i) { dict[i].prefix = -1; dict[i].suffix = (unsigned char)i; }
    int dict_size = 256;

    size_t codes_cap = input_size + 16;
    uint16_t *codes = malloc(codes_cap * sizeof(uint16_t));
    if (!codes) { free(dict); return NULL; }
    size_t codes_len = 0;

    int16_t prefix = -1;
    for (size_t i = 0; i < input_size; ++i) {
        unsigned char ch = input[i];
        int found = -1;
        if (prefix == -1) found = ch;
        else {
            for (int k = 256; k < dict_size; ++k) {
                if (dict[k].prefix == prefix && dict[k].suffix == ch) { found = k; break; }
            }
        }
        if (found != -1) prefix = found;
        else {
            if (prefix == -1) codes[codes_len++] = (uint16_t)ch;
            else codes[codes_len++] = (uint16_t)prefix;
            if (dict_size < (int)dict_cap) { dict[dict_size].prefix = prefix; dict[dict_size].suffix = ch; dict_size++; }
            prefix = ch;
        }
        if (codes_len + 4 >= codes_cap) { codes_cap *= 2; uint16_t *tmp = realloc(codes, codes_cap * sizeof(uint16_t)); if (!tmp) { free(codes); free(dict); return NULL; } codes = tmp; }
    }
    if (prefix != -1) codes[codes_len++] = (uint16_t)prefix;

    size_t byte_size = codes_len * 2;
    unsigned char *out = malloc(byte_size);
    if (!out) { free(codes); free(dict); return NULL; }
    for (size_t i = 0; i < codes_len; ++i) { uint16_t c = codes[i]; out[2*i] = (unsigned char)(c & 0xFF); out[2*i+1] = (unsigned char)((c >> 8) & 0xFF); }
    *out_size = byte_size;
    free(codes); free(dict);
    printf("[lzw] compress: codigos=%zu bytes=%zu\n", codes_len, *out_size);
    return out;
}

unsigned char* lzw_decompress(const unsigned char *input, size_t input_size, size_t *out_size) {
    if (!input || input_size == 0 || (input_size % 2) != 0) { *out_size = 0; return NULL; }
    size_t codes_len = input_size / 2;
    uint16_t *codes = malloc(codes_len * sizeof(uint16_t));
    if (!codes) return NULL;
    for (size_t i = 0; i < codes_len; ++i) { codes[i] = (uint16_t)input[2*i] | ((uint16_t)input[2*i+1] << 8); }

    size_t dict_cap = 65536; DictEntry *dict = malloc(dict_cap * sizeof(DictEntry)); if (!dict) { free(codes); return NULL; }
    for (int i = 0; i < 256; ++i) { dict[i].prefix = -1; dict[i].suffix = (unsigned char)i; }
    int dict_size = 256;

    size_t out_cap = 1024; unsigned char *out = malloc(out_cap); size_t out_len = 0;
    unsigned char *stack = malloc(dict_cap);
    if (!stack) { free(codes); free(dict); free(out); return NULL; }

    uint16_t old_code = codes[0]; if (old_code < 256) { if (out_len + 1 >= out_cap) { out_cap *= 2; out = realloc(out, out_cap); } out[out_len++] = (unsigned char)old_code; }

    for (size_t i = 1; i < codes_len; ++i) {
        uint16_t new_code = codes[i]; int len = 0; int cur = new_code;
        if (cur < dict_size) {
            while (cur != -1 && len < (int)dict_cap) { stack[len++] = dict[cur].suffix; cur = dict[cur].prefix; }
        } else {
            cur = old_code; while (cur != -1 && len < (int)dict_cap) { stack[len++] = dict[cur].suffix; cur = dict[cur].prefix; }
        }
        if (out_len + len >= out_cap) { while (out_len + len >= out_cap) out_cap *= 2; out = realloc(out, out_cap); }
        for (int j = len-1; j >= 0; --j) out[out_len++] = stack[j];
        unsigned char first_char = (len > 0) ? stack[len-1] : 0;
        if (dict_size < (int)dict_cap) { dict[dict_size].prefix = old_code; dict[dict_size].suffix = first_char; dict_size++; }
        old_code = new_code;
    }

    free(stack); free(dict); free(codes);
    *out_size = out_len; printf("[lzw] decompress: salida=%zu bytes\n", out_len);
    return out;
}