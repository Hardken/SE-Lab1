#ifndef COMPRESSION_H
#define COMPRESSION_H

#include <stddef.h>
#include <stdint.h>

unsigned char* lzw_compress(const unsigned char *input, size_t input_size, size_t *out_size);
unsigned char* lzw_decompress(const unsigned char *input, size_t input_size, size_t *out_size);

#endif // COMPRESSION_H