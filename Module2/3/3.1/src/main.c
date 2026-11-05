#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "interactive/display.h"
#include "model/chmod.h"
#include "utils/file.h"

static void print_mode(Mode mode) {
    printf("Octal:\t");
    print_mode_octal(stdout, mode);
    printf("\n");
    printf("Letter:\t");
    print_mode_letters(stdout, mode);
    printf("\n");
    printf("Binary:\t");
    print_mode_binary(stdout, mode);
    printf("\n");
}

int main(int argc, char *argv[]) {
    static const char* const ERROR_ARGS = "Некорректные аргументы.\n";
    static const char* const PROCESSED = "Внесены изменения в режим:\n";
    char *operation;
    Mode mode = MODE_NULL;
    if (argc < 2) {
        fprintf(stderr, "%s", ERROR_ARGS);
        return 1;
    }
    if (strcmp(argv[1], "file") != 0) {
        // simply convert and report
        mode = universal_convert(argv[1]);
        print_mode(mode);
        if (argc < 3) {
            return 0;
        }
        operation = argv[2];
        goto operate;
    }
    // else parse as file
    if (argc < 3) {
        fprintf(stderr, "%s", ERROR_ARGS);
        return 2;
    }
    mode = get_file_mode(argv[2]);
    print_mode(mode);
    if (argc < 4) {
        return 0;
    }
    operation = argv[3];
    goto operate;
operate:
    fprintf(stdout, "%s", PROCESSED);
    mode = universal_operate(mode, operation);
    print_mode(mode);
    return 0;
}
