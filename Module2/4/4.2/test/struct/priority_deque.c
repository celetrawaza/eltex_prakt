#include "struct/priority_deque.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>

#include "tests.h"

static const int set1[] = {1,2,3,45,6,67,7,8,9,0,124,423,3564,};
static const queue_priority_t set2[] = {1,2,3,45,6,67,7,8,9,0,1,2,1,};

static int check_ordering(Deque *self) {
    queue_priority_t last_priority = DEQUE_PRIORITY_MIN;
    for (Node *node = self->start; node; node = node->next) {
        assert(node->priority <= last_priority);
        last_priority = node->priority;
    }
    return 0;
}

int test_deque_order() {
    const int *values = set1;
    size_t length = sizeof(set1) / sizeof(set1[0]);
    Deque *deque = Deque__create();

    size_t size = 0;
    // assert insert at start
    for (int i = 0; i < length; i++) {
        Deque__push(deque, &values[i]);
        check_ordering(deque);
        assert(deque->start->element == &values[i]);
        size++;
        assert(size == Deque__size(deque));
    }
    // assert pop from end
    for (int i = 0; i < length; i++) {
        void *got = Deque__pop(deque);
        check_ordering(deque);
        assert(got == &values[i]);
        size--;
        assert(size == Deque__size(deque));
    }

    Deque__delete(deque);
    return 0;
}

int test_deque_order_priority() {
    const int *values = set1;
    size_t length1 = sizeof(set1) / sizeof(set1[0]);
    const queue_priority_t *priorities = set2;
    size_t length2 = sizeof(set2) / sizeof(set2[0]);
    size_t length = (length1 < length2) ? length1 : length2;
    Deque *deque = Deque__create();

    size_t size = 0;
    // assert insert at start
    for (int i = 0; i < length; i++) {
        Deque__push_priority(deque, &values[i], priorities[i]);
        check_ordering(deque);
        size++;
        assert(size == Deque__size(deque));
    }
    // assert pop from end
    for (int i = 0; i < length; i++) {
        Node *prelast = deque->end;
        if (prelast) {
            prelast = prelast->prev;
        } else {
            fprintf(stderr, "Only element in queue, consider debugging size/insert\n");
        }
        void *got = Deque__pop(deque);
        check_ordering(deque);
        assert(deque->end == prelast);
        size--;
        assert(size == Deque__size(deque));
    }

    Deque__delete(deque);
    return 0;
}
