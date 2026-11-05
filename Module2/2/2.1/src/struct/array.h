#ifndef INC_2_1_ARRAY_H
#define INC_2_1_ARRAY_H

typedef struct Array {
    void** items;
    int size;
    int capacity;
} Array;

// void Array__init(Array* self);
Array* Array__create();
void Array__reset(Array* self);
void Array__delete(Array* self);

void Array__add(Array* self, void* item);
void Array__insert(Array* self, int index, void* item);
void Array__remove(Array* self, int index);

void Array__resize(Array *self, int newCapacity);
void Array__resizeIfNeeded(Array *self);

#endif //INC_2_1_ARRAY_H
