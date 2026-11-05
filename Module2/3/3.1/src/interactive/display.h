#ifndef INC_3_1_DISPLAY_H
#define INC_3_1_DISPLAY_H
#include <stdio.h>

#include "model/chmod.h"

void print_mode_binary(FILE* output, Mode mode);
void print_mode_octal(FILE* output, Mode mode);
void print_mode_letters(FILE* output, Mode mode);

void print_perms_binary(FILE* output, bitmap bits);
void print_perms_octal(FILE* output, bitmap bits);
void print_perms_letters(FILE* output, bitmap bits);

#endif //INC_3_1_DISPLAY_H
