#include "phonebook.h"

#include <stdlib.h>
#include <string.h>

// todo maybe remove
#define PHONEBOOK_ROLE_SIZE 1

void Phonebook__init(Phonebook *self, FullName *fullName, Array* phones, char* role) {
    self->name = fullName;
    self->phones = phones;
    self->role = role;
}

Phonebook* Phonebook__create(char *firstName, char *lastName) {
    Phonebook* out = malloc(sizeof(Phonebook));
    FullName *fullName = FullName__create(firstName, lastName);
    Array *phones = Array__create();
    char *role = malloc(sizeof(char) * PHONEBOOK_ROLE_SIZE);
    role[0] = '\0';
    Phonebook__init(out, fullName, phones, role);
    return out;
}

void Phonebook__reset(Phonebook *self) {
    if (self->name) FullName__delete(self->name);
    for (int i = 0; i < self->phones->size; i++) {
        free(self->phones->items[i]);
    }
    if (self->phones) Array__delete(self->phones);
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
    for (i = 0; i < a->phones->size && i < b->phones->size; i++) {
        res = strcmp((char*)a->phones->items[i], (char*)b->phones->items[i]);
        if (res != 0) return res;
    }
    if (a->phones->size == b->phones->size) return 0;
    if (i >= a->phones->size) return 1;
    if (i >= b->phones->size) return -1;
    return 0;
}
