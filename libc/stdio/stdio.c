#include <stdio.h>

static FILE __stdout;
static FILE __stderr;

FILE* stdout = &__stdout;
FILE* stderr = &__stderr;
