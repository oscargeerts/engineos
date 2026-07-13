#include <stdio.h>
#include <string.h>

size_t fread(void* restrict ptr, size_t size, size_t n, FILE* restrict stream) {
    size_t max_read = stream->size - stream->curr_pos;
    size_t read_size = size * n;

    if (read_size > max_read) {
        stream->eof = 1;
        read_size = max_read;
    }

    memcpy(ptr, stream->buf + stream->curr_pos, read_size);
    stream->curr_pos += read_size;
    return read_size;
}
