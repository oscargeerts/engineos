#include <stdio.h>

int fseek(FILE* stream, long offset, int whence) {
    switch (whence) {
        case SEEK_SET: break;
        case SEEK_CUR: offset += stream->curr_pos; break;
        case SEEK_END: offset += stream->size;
    }

    if (offset < 0) return -1;
    if (offset >= (long)stream->size) {stream->eof = 1; return -1;}

    stream->curr_pos = offset;
    stream->eof = 0;
    return 0;
}
