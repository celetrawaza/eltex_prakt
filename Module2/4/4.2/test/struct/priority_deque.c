#include "struct/priority_deque.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "tests.h"

#define SET_SIZE 10000

static int set_elements[SET_SIZE];
static queue_priority_t set_priorities[SET_SIZE];

static int check_ordering(Deque *self) {
    queue_priority_t last_priority = DEQUE_PRIORITY_MIN;
    for (Node *node = self->start; node; node = node->next) {
        assert(node->priority <= last_priority);
        last_priority = node->priority;
    }
    return 0;
}

static int fill_values(int set[], size_t size, int max) {
    for (int i = 0; i < size; i++) {
        set[i] = rand() % max;
    }
}

static int fill_priorities(queue_priority_t set[], size_t size) {
    for (int i = 0; i < size; i++) {
        set[i] = rand() % (DEQUE_PRIORITY_MAX - DEQUE_PRIORITY_MIN) + DEQUE_PRIORITY_MIN;
    }
}

int test_deque_order() {
    srand(time(NULL));
    int *values = set_elements;
    size_t length = sizeof(set_elements) / sizeof(set_elements[0]);
    fill_values(values, length, length/10);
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
    srand(time(NULL));
    int *values = set_elements;
    size_t length_values = sizeof(set_elements) / sizeof(set_elements[0]);
    fill_values(values, length_values, length_values/10);
    queue_priority_t *priorities = set_priorities;
    size_t length2 = sizeof(set_priorities) / sizeof(set_priorities[0]);
    fill_priorities(priorities, length2);
    size_t length = (length_values < length2) ? length_values : length2;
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
