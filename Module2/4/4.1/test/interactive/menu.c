#include "interactive/menu.h"

#include <assert.h>
#include <string.h>

#include "tests.h"
#include "struct/phonebook.h"

static char* names[] = {
    "qwe", "asd", "ewq", "dsa", "rty", NULL
};
static char* numbers[] = {
    "123789456", "234809765", NULL
};

static Deque* data;

static int test_menu_add() {
    // todo consider random selection
    size_t initSize = Deque__size(data);
    for (int i = 0; ; i++) {
        char* firstName = names[i*2];
        if (!firstName) break;
        char* lastName = names[i*2+1];
        if (!lastName) break;
        Menu__add(data, firstName, lastName);
        assert(Deque__size(data) == initSize+i+1);
        Phonebook* phonebook = Phonebook__create(firstName, lastName);
        assert(0==Phonebook__compare((Phonebook*)Deque__get_index(data, initSize+i), phonebook));
        Phonebook__delete(phonebook);
    }
    return 0;
}

static int test_menu_edit() {
    Menu__add(data, "a", "b");
    int index = Deque__size(data)-1;
    Phonebook *phonebook = Deque__get_index(data, index);
    char *string;
    // first name
    string = names[0];
    Menu__edit(data, FIRST_NAME, index, &string);
    assert(0==strcmp(phonebook->name->firstName, string));
    // middle name
    string = names[1];
    Menu__edit(data, MIDDLE_NAME, index, &string);
    assert(0==strcmp(phonebook->name->middleName, string));
    // first name
    string = names[2];
    Menu__edit(data, LAST_NAME, index, &string);
    assert(0==strcmp(phonebook->name->lastName, string));
    // first name
    string = names[3];
    Menu__edit(data, ROLE, index, &string);
    assert(0==strcmp(phonebook->role, string));
    // phones
    int phones = 0;
    assert(phones == Deque__size(phonebook->phones));
    string = numbers[phones];
    Menu__edit(data, PHONE_ADD, index, &string);
    assert(phones+1 == Deque__size(phonebook->phones));
    assert(0==strcmp((char*)Deque__get_index(phonebook->phones, phones), string));
    phones++;
    for (int i = phones; numbers[i] != NULL; i++) {
        string = numbers[i];
        Menu__edit(data, PHONE_ADD, index, &string);
        assert(phones+1 == Deque__size(phonebook->phones));
        // assert(0==strcmp((char*)Deque__get_index(phonebook->phones, phones), string));
        int removalIndex = 0;
        Menu__edit(data, PHONE_REMOVE, index, &removalIndex);
        assert(phones == Deque__size(phonebook->phones));
    }

    return 0;
}

static int test_menu_remove() {
    int size = Deque__size(data);
    Menu__remove(data, -1);
    assert(Deque__size(data) == size);
    Menu__remove(data, size);
    assert(Deque__size(data) == size);

    if (size <= 0) return 0;
    Menu__remove(data, size/2);
    assert(Deque__size(data) == size-1);

    return 0;
}

int test_menu() {
    data = Deque__create((queue_comparator_t)Phonebook__compare);

    assert(0==test_menu_add());
    assert(0==test_menu_remove());
    assert(0==test_menu_remove());
    assert(0==test_menu_edit());
    assert(0==test_menu_add());
    assert(0==test_menu_remove());

    for (int i = 0; i < Deque__size(data); i++) {
        Phonebook__delete((Phonebook*)Deque__get_index(data, i));
    }
    Deque__delete(data);
    return 0;
}
