#include "phonebook.h"

#include <stdlib.h>
#include <string.h>

#include "sorted_deque.h"

// todo maybe remove
#define PHONEBOOK_ROLE_SIZE 1

void Phonebook__init(Phonebook *self, FullName *fullName, Deque* phones, char* role) {
    self->name = fullName;
    self->phones = phones;
    self->role = role;
}

Phonebook* Phonebook__create(char *firstName, char *lastName) {
    Phonebook* out = malloc(sizeof(Phonebook));
    FullName *fullName = FullName__create(firstName, lastName);
    Deque *phones = Deque__create((queue_comparator_t)strcmp);
    char *role = malloc(sizeof(char) * PHONEBOOK_ROLE_SIZE);
    role[0] = '\0';
    Phonebook__init(out, fullName, phones, role);
    return out;
}

void Phonebook__reset(Phonebook *self) {
    if (self->name) FullName__delete(self->name);
    // for (int i = 0; i < Deque__size(self->phones); i++) {
    //     free(self->phones->items[i]);
    // }
    if (self->phones) {
        for (Node *node = self->phones->start; node != NULL; node = node->next) {
            free(node->element);
        }
        Deque__delete(self->phones);
    }
    if (self->role) free(self->role);
}

void Phonebook__delete(Phonebook *self) {
    if (!self) return;
    Phonebook__reset(self);
    free(self);
}

int Phonebook__compare(Phonebook *a, Phonebook *b) {
    int res;
    res = FullName__compare(a->name, b->name);
    if (res != 0) return res;
    res = strcmp(a->role, b->role);
    if (res != 0) return res;
    int i;
    for (i = 0; i < Deque__size(a->phones) && i < Deque__size(b->phones); i++) {
        res = strcmp(
            (char*)Deque__get_index(a->phones, i),
            (char*)Deque__get_index(b->phones, i)
        );
        if (res != 0) return res;
    }
    if (Deque__size(a->phones) == Deque__size(b->phones)) return 0;
    if (i >= Deque__size(a->phones)) return 1;
    if (i >= Deque__size(b->phones)) return -1;
    return 0;
}
