#ifndef INC_2_1_MENU_H
#define INC_2_1_MENU_H
#include <stdio.h>

#include "struct/array.h"

enum EditType {
    FIRST_NAME,
    LAST_NAME,
    MIDDLE_NAME,
    ROLE,
    PHONE_ADD,
    PHONE_REMOVE,
};

void Menu__inter__start(FILE* output, FILE* input, Array* data);
void Menu__inter__add(FILE* output, FILE* input, Array* data);
void Menu__inter__print(FILE* output, FILE* input, Array* data);
void Menu__inter__edit(FILE* output, FILE* input, Array* data);
void Menu__inter__remove(FILE* output, FILE* input, Array* data);

void Menu__add(Array* data, char *firstName, char *lastName);
void Menu__edit(Array* data, enum EditType editType, int index, void *value);
void Menu__remove(Array* data, int index);

#endif //INC_2_1_MENU_H
