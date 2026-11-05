#include "display.h"

#include "utils/helpers.h"
#include "utils/io.h"

static char* const NONE = "нет";

void printFullName(FILE *output, FullName *fullname) {
    multiprint(output, " ", 3,
        fullname->firstName, fullname->middleName, fullname->lastName
    );
}

void printPhonebook(FILE* output, Phonebook *phonebook) {
    fprintf(output, "");
    printFullName(output, phonebook->name);
    fprintf(output, ": роль - ");
    fprintf(output, "%s",
        (IS_EMPTY(phonebook->role)) ? NONE : phonebook->role
    );
    fprintf(output, ", номера - ");
    if (phonebook->phones->size <= 0) {
        fprintf(output, "%s", NONE);
    }
    for (int i = 0; i < phonebook->phones->size; i++) {
        if (i > 0) fprintf(output, ", ");
        fprintf(output, "%s", (char*)phonebook->phones->items[i]);
    }
    // todo consider adding
    // fprintf(output, "\n");
}

// void printAllPhonebooks(Array *phonebooks, FILE* output) {
//     for (int i = 0; i < phonebooks->size; i++) {
//     }
// }
