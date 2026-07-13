#include <stdio.h>
#include <string.h>

size_t fwrite(const void* restrict ptr, size_t size, size_t nitems, FILE* restrict stream) {
    size_t max_write = stream->size - stream->curr_pos;
    size_t write_size = size * nitems;

    if (write_size > max_write) {
        stream->eof = 1;
        write_size = max_write;
    }

    memcpy(stream->buf + stream->curr_pos, ptr, write_size);
    stream->curr_pos += write_size;
    return write_size;
}
