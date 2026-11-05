#include "fullname.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../utils/helpers.h"

#define FULLNAME_FIELDS 3

// todo duplicate or provided?

void FullName__init(FullName* self, char* firstName, char* lastName, char* middleName) {
    self->firstName = firstName;
    self->lastName = lastName;
    self->middleName = middleName;
}

FullName* FullName__create(char* firstName, char* lastName) {
    FullName* out = malloc(sizeof(FullName));
    char *firstNameOwn = strdup(firstName);
    char *lastNameOwn = strdup(lastName);
    FullName__init(out, firstNameOwn, lastNameOwn, NULL);
    return out;
}

void FullName__reset(FullName* self) {
    if (self->firstName) free(self->firstName);
    if (self->lastName) free(self->lastName);
    if (self->middleName) free(self->middleName);
}

void FullName__delete(FullName* self) {
    if (!self) return;
    FullName__reset(self);
    free(self);
}

int FullName__compare(FullName *a, FullName *b) {
    char *pairs[FULLNAME_FIELDS][2] = {
        {a->firstName, b->firstName},
        {a->middleName, b->middleName},
        {a->lastName, b->lastName},
    };
    for (int i = 0; i < FULLNAME_FIELDS; i++) {
        if (IS_EMPTY(pairs[i][0]) && IS_EMPTY(pairs[i][1])) continue;
        if (IS_EMPTY(pairs[i][0])) return -1;
        if (IS_EMPTY(pairs[i][1])) return 1;
        int res = strcmp(pairs[i][0], pairs[i][1]);
        if (res != 0) return res;
    }
    return 0;
}
