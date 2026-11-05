#include "struct/array.h"

#include <assert.h>
#include <stdlib.h>

#include "tests.h"

static Array* array;

static int test_array_insert() {
    const static int span = 3;
    const int dataSize = span*2+1;
    // int data[10] = {1,2,3,4,5,6,7,8,9};
    int *data = malloc(sizeof(int)*(dataSize));
    for (int i = 0; i < dataSize; i++) {
        data[i] = i+1;
    }
    int size = 0;

    // 1, 2, 3
    for (int i = 0; i < span; i++) {
        Array__add(array, &data[i]);
        assert(++size == array->size);
    }
    // check
    for (int i = 0; i < span; i++) {
        assert(*(int*)array->items[i] == data[i]);
    }
    // 4, 1, 5, 2, 6, 3, 7
    for (int i = 0; i <= span; i++) {
        Array__insert(array, 2*i, &data[i+span]);
        assert(++size == array->size);
    }
    // check
    for (int i = 0; i < span; i++) {
        assert(*(int*)array->items[i*2+1] == data[i]);
        assert(*(int*)array->items[i*2] == data[i+span]);
    }
    assert(*(int*)array->items[span*2] == data[span*2]);

    free(data);
    return 0;
}

static int test_array_remove_oob() {
    int size = array->size;
    Array__remove(array, -1);
    assert(size == array->size);
    Array__remove(array, size);
    assert(size == array->size);
    return 0;
}

int test_array() {
    array = Array__create();

    assert(0==test_array_insert());
    assert(0==test_array_remove_oob());

    Array__delete(array);
    return 0;
}
