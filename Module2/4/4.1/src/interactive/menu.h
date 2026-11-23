#ifndef INC_2_1_MENU_H
#define INC_2_1_MENU_H
#include <stdio.h>

#include "struct/sorted_deque.h"

enum EditType {
    FIRST_NAME,
    LAST_NAME,
    MIDDLE_NAME,
    ROLE,
    PHONE_ADD,
    PHONE_REMOVE,
};

void Menu__inter__start(FILE* output, FILE* input, Deque* data);
void Menu__inter__add(FILE* output, FILE* input, Deque* data);
void Menu__inter__print(FILE* output, FILE* input, Deque* data);
void Menu__inter__edit(FILE* output, FILE* input, Deque* data);
void Menu__inter__remove(FILE* output, FILE* input, Deque* data);

void Menu__add(Deque* data, char *firstName, char *lastName);
void Menu__edit(Deque* data, enum EditType editType, int index, void *value);
void Menu__remove(Deque* data, int index);

#endif //INC_2_1_MENU_H
