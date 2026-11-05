#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interactive/display.h"
#include "interactive/menu.h"
#include "struct/phonebook.h"
#include "utils/helpers.h"
#include "utils/io.h"
#include "utils/stringop.h"

int main(void) {
    Array *data = Array__create();
    Menu__inter__start(stdout, stdin, data);
    for (int i = 0; i < data->size; i++) {
        Phonebook__delete(data->items[i]);
    }
    Array__delete(data);

    return 0;
}
