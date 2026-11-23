#ifndef INC_2_1_FULLNAME_H
#define INC_2_1_FULLNAME_H

typedef struct FullName {
    char* firstName;
    char* lastName;
    char* middleName;
} FullName;

void FullName__init(FullName* self, char* firstName, char* lastName, char* middleName);
FullName* FullName__create(char* firstName, char* lastName);
void FullName__reset(FullName* self);
void FullName__delete(FullName* self);

int FullName__compare(FullName *a, FullName *b);

#endif //INC_2_1_FULLNAME_H
