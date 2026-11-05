#ifndef INC_2_1_INPUT_H
#define INC_2_1_INPUT_H

#include <stdio.h>

size_t readline(char **lineptr, size_t *n, FILE *stream);
void multiprint(FILE* output, char* separator, int count, ...);

#endif //INC_2_1_INPUT_H
