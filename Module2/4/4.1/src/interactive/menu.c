#include "menu.h"

#include <stdlib.h>
#include <string.h>

#include "display.h"
#include "struct/phonebook.h"
#include "utils/helpers.h"
#include "utils/io.h"

static char* const PROMPT_INDEX = "Выберите номер для изменения (0 для отмены):\n";
static char* const PROMPT_STRING = "Введите значение: ";
static char* const ERROR_OOB = "Индекс за пределами!\n";
static char* const ERROR_OPTION = "Некорректная опция!\n";

void Menu__inter__start(FILE* output, FILE* input, Deque *data) {
    static char* const GREETING = "\tТелефонный справочник\n";
    static char* const PROMPT =
        "\n"
        "1) Отобразить абонентов\n"
        "2) Добавить абонента\n"
        "3) Изменить абонента\n"
        "4) Удалить абонента\n"
        "0) Выход\n"
        "> "
    ;

    fprintf(output, "%s", GREETING);
    int status = 1;
    while (status) {
        fprintf(output, "%s", PROMPT);
        int option;
        fscanf(input, " %d", &option);
        fscanf(input, "%*c");
        switch (option) {
            case 1: Menu__inter__print(output, input, data); break;
            case 2: Menu__inter__add(output, input, data); break;
            case 3: Menu__inter__edit(output, input, data); break;
            case 4: Menu__inter__remove(output, input, data); break;
            case 0: status = 0; break;
            default:
                fprintf(output, "%s", ERROR_OPTION);
        }
    }
}

void Menu__inter__add(FILE *output, FILE *input, Deque *data) {
    static char* const PROMPT_FIRST_NAME = "Введите имя: ";
    static char* const PROMPT_LAST_NAME = "Введите фамилию: ";

    char *firstName = NULL;
    size_t firstNameSize;
    fprintf(output, "%s", PROMPT_FIRST_NAME);
    readline(&firstName, &firstNameSize, input);

    char *lastName = NULL;
    size_t lastNameSize;
    fprintf(output, "%s", PROMPT_LAST_NAME);
    readline(&lastName, &lastNameSize, input);

    Menu__add(data, firstName, lastName);

    free(firstName);
    free(lastName);
}

void Menu__inter__print(FILE *output, FILE *input, Deque *data) {
    static char* const GREETING = "Абоненты в телефонном справочнике:\n";
    static char* const GREETING_NONE = "Телефонный справочник не содержит абонентов.\n";
    if (Deque__size(data) <= 0) {
        fprintf(output, "%s", GREETING_NONE);
        return;
    }
    fprintf(output, "%s", GREETING);
    for (int i = 0; i < Deque__size(data); i++) {
        fprintf(output, "%d) ", i+1);
        printPhonebook(output, Deque__get_index(data, i));
        fprintf(output, "\n");
    }
}

static void Menu__inter__edit_phone_remove(FILE *output, FILE *input, Deque *data, int index) {
    int option;
    fprintf(output, "%s", PROMPT_INDEX);
    fscanf(input, " %d", &option);
    fscanf(input, "%*c");
    option--;
    if (option < 0 || option >= Deque__size(((Phonebook*)Deque__get_index(data, index))->phones)) {
        fprintf(output, "%s", ERROR_OOB);
        return;
    }
    Menu__edit(data, PHONE_REMOVE, index, &option);
}

static void Menu__inter__edit_phone(FILE *output, FILE *input, Deque *data, int index) {
    static char* const PROMPT_OPERATION =
        "Выберите операцию (0 для отмены):\n"
        "1) Добавить\n"
        "2) Удалить\n"
        "> "
    ;

    char *string = NULL;
    size_t size;
    int option;
    fprintf(output, "%s", PROMPT_OPERATION);
    fscanf(input, " %d", &option);
    fscanf(input, "%*c");
    switch (option) {
        case 1:
            fprintf(output, "%s", PROMPT_STRING);
            readline(&string, &size, input);
            Menu__edit(data, PHONE_ADD, index, &string);
            free(string);
            return;
            break;
        case 2:
            Menu__inter__edit_phone_remove(output, input, data, index);
            return;
            break;
        default:
            fprintf(output, "%s", ERROR_OPTION);
            return;
    }
}

void Menu__inter__edit(FILE *output, FILE *input, Deque *data) {
    static char* const PROMPT_FIELD =
        "Выберите номер поля для изменения (0 для отмены):\n"
        "1) Имя\n"
        "2) Фамилия\n"
        "3) Псевдоним\n"
        "4) Роль\n"
        "5) Контакты\n"
        "> "
    ;

    Menu__inter__print(output, input, data);

    if (Deque__size(data) <= 0) {
        return;
    }

    int option;
    char *string = NULL;
    size_t size;

    fprintf(output, "%s", PROMPT_INDEX);
    fscanf(input, " %d", &option);
    fscanf(input, "%*c");
    option--;
    if (option < 0 || option >= Deque__size(data)) {
        fprintf(output, "%s", ERROR_OOB);
        return;
    }
    int index = option;

    fprintf(output, "%s", PROMPT_FIELD);
    fscanf(input, " %d", &option);
    fscanf(input, "%*c");
    switch (option) {
        case 1:
            fprintf(output, "%s", PROMPT_STRING);
            readline(&string, &size, input);
            Menu__edit(data, FIRST_NAME, index, &string);
            free(string);
            return;
            break;
        case 2:
            fprintf(output, "%s", PROMPT_STRING);
            readline(&string, &size, input);
            Menu__edit(data, LAST_NAME, index, &string);
            free(string);
            return;
            break;
        case 3:
            fprintf(output, "%s", PROMPT_STRING);
            readline(&string, &size, input);
            Menu__edit(data, MIDDLE_NAME, index, &string);
            free(string);
            return;
            break;
        case 4:
            fprintf(output, "%s", PROMPT_STRING);
            readline(&string, &size, input);
            Menu__edit(data, ROLE, index, &string);
            free(string);
            return;
            break;
        case 5:
            Menu__inter__edit_phone(output, input, data, index);
            break;
        case 0:
            return;
            break;
        default:
            fprintf(output, "%s", ERROR_OPTION);
            return;
    }
}

void Menu__inter__remove(FILE *output, FILE *input, Deque *data) {
    static char* const PROMPT = "Введите номер абонента для удаления (0 для отмены): ";

    Menu__inter__print(output, input, data);

    if (Deque__size(data) <= 0) {
        return;
    }

    fprintf(output, "%s", PROMPT);
    int option;
    fscanf(input, " %d", &option);
    fscanf(input, "%*c");

    if (option == 0) return;
    option--;
    if (option < 0 || option >= Deque__size(data)) {
        fprintf(output, "%s", ERROR_OOB);
        return;
    }

    Menu__remove(data, option);
}

void Menu__add(Deque *data, char *firstName, char *lastName) {
    Phonebook *phonebook = Phonebook__create(firstName, lastName);
    Deque__push(data, phonebook);
}

void Menu__edit(Deque *data, enum EditType editType, int index, void *value) {
    char *string;
    int number;
    switch (editType) {
        case FIRST_NAME:
            FREE_NULLABLE(((Phonebook*) Deque__get_index(data, index))->name->firstName);
            ((Phonebook*) Deque__get_index(data, index))->name->firstName = strdup(*(char**)value);
            Deque__update_element(data, Deque__get_index(data, index));
            break;
        case LAST_NAME:
            FREE_NULLABLE(((Phonebook*) Deque__get_index(data, index))->name->lastName);
            ((Phonebook*) Deque__get_index(data, index))->name->lastName = strdup(*(char**)value);
            Deque__update_element(data, Deque__get_index(data, index));
            break;
        case MIDDLE_NAME:
            FREE_NULLABLE(((Phonebook*) Deque__get_index(data, index))->name->middleName);
            ((Phonebook*) Deque__get_index(data, index))->name->middleName = strdup(*(char**)value);
            Deque__update_element(data, Deque__get_index(data, index));
            break;
        case ROLE:
            FREE_NULLABLE(((Phonebook*) Deque__get_index(data, index))->role);
            ((Phonebook*) Deque__get_index(data, index))->role = strdup(*(char**)value);
            Deque__update_element(data, Deque__get_index(data, index));
            break;
        case PHONE_ADD:
            string = strdup(*(char**)value);
            Deque__push(((Phonebook*) Deque__get_index(data, index))->phones, string);
            Deque__update_element(data, Deque__get_index(data, index));
            break;
        case PHONE_REMOVE:
            number = *(int*)value;
            // string = (char*)((Phonebook*)Deque__get_index(data, index))->phones->items[number];
            string = (char*)Deque__get_index(((Phonebook*)Deque__get_index(data, index))->phones, number);
            FREE_NULLABLE(string);
            Deque__pop_index(((Phonebook*)Deque__get_index(data, index))->phones, number);
            Deque__update_element(data, Deque__get_index(data, index));
            break;
    }
}

void Menu__remove(Deque *data, int index) {
    if (index < 0 || index >= Deque__size(data)) return;
    Phonebook *phonebook = (Phonebook*)Deque__get_index(data, index);
    Phonebook__delete(phonebook);
    Deque__pop_index(data, index);
}
