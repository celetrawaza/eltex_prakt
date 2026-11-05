#include "display.h"

void print_mode_binary(FILE *output, Mode mode) {
    for (size_t i = 0; i < ROLES_COUNT; i++) {
        if (i > 0) fprintf(output, " ");
        print_perms_binary(output, perms_by_index(mode, i));
    }
}

void print_mode_octal(FILE *output, Mode mode) {
    for (size_t i = 0; i < ROLES_COUNT; i++) {
        print_perms_octal(output, perms_by_index(mode, i));
    }
}

void print_mode_letters(FILE *output, Mode mode) {
    for (size_t i = 0; i < ROLES_COUNT; i++) {
        print_perms_letters(output, perms_by_index(mode, i));
    }
}

void print_perms_binary(FILE *output, bitmap bits) {
    for (size_t pos = PERMS_COUNT-1; pos+1 > 0; pos--) {
        fprintf(output, "%d", bitget(bits, pos) ? 1 : 0);
    }
}

void print_perms_octal(FILE *output, bitmap bits) {
    fprintf(output, "%o", bits);
}

void print_perms_letters(FILE *output, bitmap bits) {
    for (size_t i = PERMS_COUNT-1; i+1 > 0; i--) {
        char out = bit_to_perm(bitget(bits, i));
        fprintf(output, "%c", (out != '\0') ? out : '-');
    }
}
