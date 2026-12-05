#include "struct/sorted_deque.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "tests.h"

#define SET_SIZE 1000

static int set[SET_SIZE];
#define OUT_OF_ORDER (-10000)

static int check_ordering(Deque *self) {
    for (Node *node = self->start; node && node->next; node = node->next) {
        if (!(self->comparator(node->element, node->next->element) >= 0)) {
            return 1;
        }
    }
    return 0;
}

static int comparator_int(void *a, void *b) {
    int out = *(int*)a - *(int*)b;
    // fprintf(stderr, "Comparing\t%d\t%d\treturn\t%d\n", *(int*)a, *(int*)b, out);
    return out;
}

static int fill_values(int set[], size_t size, int max) {
    for (int i = 0; i < size; i++) {
        set[i] = rand() % max;
    }
}

int test_deque_order() {
    srand(time(NULL));
    int *values = set;
    size_t length = sizeof(set) / sizeof(set[0]);
    fill_values(set, length, length/10);
    // const queue_priority_t *priorities = set2;
    // size_t length2 = sizeof(set2) / sizeof(set2[0]);
    Deque *deque = Deque__create(comparator_int);

    size_t size = 0;
    // assert insert at start
    for (int i = 0; i < length; i++) {
        Deque__push(deque, &values[i]);
        assert(0==check_ordering(deque));
        size++;
        assert(size == Deque__size(deque));
    }
    // test change
    int temp = values[length/2];
    values[length/2] = OUT_OF_ORDER;
    assert(0 != check_ordering(deque)); // !=
    /* // one of the two treatments
    // revert change
    values[length/2] = temp;
    /*/
    // update index
    fprintf(stderr, "Check element %d\n", *(int*)Deque__get_index(deque, length/2));
    Deque__update_element(deque, &values[length/2]);
    assert(0 == check_ordering(deque));
    //*/
    // assert pop from end
    for (int i = 0; i < length; i++) {
        Node *prelast = deque->end;
        if (prelast) {
            prelast = prelast->prev;
        } else {
            fprintf(stderr, "Only element in queue, consider debugging size/insert\n");
        }
        void *got = Deque__pop(deque);
        assert(0==check_ordering(deque));
        assert(deque->end == prelast);
        size--;
        assert(size == Deque__size(deque));
    }

    Deque__delete(deque);
    return 0;
}
