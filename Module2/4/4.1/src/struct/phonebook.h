#ifndef INC_2_1_PHONEBOOK_H
#define INC_2_1_PHONEBOOK_H
#include "fullname.h"
#include "sorted_deque.h"

typedef struct Phonebook {
    FullName* name;
    char* role;
    Deque* phones;
} Phonebook;

void Phonebook__init(Phonebook *self, FullName *fullName, Deque* phones, char* role);
Phonebook* Phonebook__create(char* firstName, char* lastName);
void Phonebook__reset(Phonebook* self);
void Phonebook__delete(Phonebook* self);

int Phonebook__compare(Phonebook *a, Phonebook *b);

#endif //INC_2_1_PHONEBOOK_H
