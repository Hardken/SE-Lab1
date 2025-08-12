
#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

unsigned char* read_file_into_buffer(const char *path, size_t *out_size);
int write_buffer_to_file(const char *path, const unsigned char *buf, size_t size);

#endif // UTILS_H
