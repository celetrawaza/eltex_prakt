#include <stdio.h>

#include "interactive/menu.h"
#include "struct/phonebook.h"

int main(void) {
    Deque *data = Deque__create((queue_comparator_t)Phonebook__compare);
    Menu__inter__start(stdout, stdin, data);
    for (int i = 0; i < Deque__size(data); i++) {
        Phonebook__delete(Deque__get_index(data, i));
    }
    Deque__delete(data);

    return 0;
}
