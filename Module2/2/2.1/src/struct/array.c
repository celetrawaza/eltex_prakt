#include "array.h"

#include <stdlib.h>

// todo consider restoring init
//
// void Array__init(Array *self) {
//     self->size = 0;
//     self->capacity = 4;
//     self->items = malloc(sizeof(void*) * self->capacity);
// }

Array * Array__create() {
    Array *self = malloc(sizeof(Array));
    // Array__init(self);
    self->size = 0;
    self->capacity = 4;
    self->items = malloc(sizeof(void*) * self->capacity);
    return self;
}

void Array__reset(Array *self) {
    if (self->items) free(self->items);
    self->items = NULL; // todo check if need to do this
    self->capacity = 0;
}

void Array__delete(Array *self) {
    if (!self) return;
    Array__reset(self);
    free(self);
}

void Array__add(Array *self, void *item) {
    Array__insert(self, self->size, item);
}

void Array__insert(Array *self, int index, void *item) {
    Array__resizeIfNeeded(self);
    for (int i = self->size; i > index; i--) {
        self->items[i] = self->items[i - 1];
    }
    self->items[index] = item;
    self->size++;
}

void Array__resize(Array *self, int newCapacity) {
    self->items = realloc(self->items, sizeof(void*) * newCapacity);
    self->capacity = newCapacity;
}

void Array__resizeIfNeeded(Array *self) {
    if (self->size < self->capacity) return;
    Array__resize(self, self->capacity * 2);
}

void Array__remove(Array *self, int index) {
    if (index < 0 || index >= self->size) return;
    for (int i = index; i < self->size-1; i++) {
        self->items[i] = self->items[i+1];
    }
    self->size--;
}
