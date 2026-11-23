#include "sorted_deque.h"

#include <stdlib.h>

void Deque__update_element(Deque *self, void* element) {
    Node *node;
    for (node = self->start; node; node = node->next) {
        if (node->element == element) break;
    }
    if (!node) return;
    Deque__splice(self, node);
    Deque__push(self, element);
}

void * Deque__get_index(Deque *self, size_t index) {
    if (index < 0) return NULL;
    for (Node *node = self->start; node; node = node->next) {
        if (index == 0) return node->element;
        index--;
    }
    return NULL;
}

void * Deque__pop_index(Deque *self, size_t index) {
    if (index < 0) return NULL;
    for (Node *node = self->start; node; node = node->next) {
        if (index == 0) return Deque__pop_select(self, node);
        index--;
    }
    return NULL;
}

Node * Node__create(void *element) {
    Node *node = (Node *) malloc(sizeof(Node));
    node->element = element;
    node->next = NULL;
    node->prev = NULL;
    return node;
}

void Node__delete(Node *self) {
    if (!self) return;
    free(self);
}

Deque * Deque__create(queue_comparator_t comparator) {
    Deque * queue = (Deque *) malloc(sizeof(Deque));
    queue->start = NULL;
    queue->end = NULL;
    queue->comparator = comparator;
    return queue;
}

void Deque__delete(Deque *self) {
    if (!self) return;
    while (self->start) {
        Node *next = self->start->next;
        Node__delete(self->start);
        self->start = next;
    }
    free(self);
}

void Deque__splice(Deque *self, Node *node) {
    if (node == NULL) {
        return;
    }

    // get neighbors
    Node *prev = node->prev;
    Node *next = node->next;
    // relink neighbors
    if (prev) prev->next = next;
    if (next) next->prev = prev;
    // relink pointers
    if (node == self->end) self->end = prev;
    if (node == self->start) self->start = next;

    // Node__delete(node);
}

void Deque__insert(Deque *self, Node *node, Node *next) {
    if (self == NULL) return;
    if (node == NULL) return;
    Node *prev = (next == NULL) ? self->end : next->prev;
    // link with neighbors
    node->next = next;
    node->prev = prev;
    // link with this
    if (next) next->prev = node;
    if (prev) prev->next = node;
    // link as start and end
    if (prev == NULL) self->start = node;
    if (next == NULL) self->end = node;
}

Node *Deque__search(Deque *self, void* element) {
    Node* top_closest = self->start;
    while (top_closest && self->comparator(top_closest->element, element) > 0) {
        top_closest = top_closest->next;
    }
    return top_closest;
}

void Deque__push(Deque *self, void *element) {
    Node *next = Deque__search(self, element);
    Node *node = Node__create(element);
    // => insert 1) at end; 2) before this element
    Deque__insert(self, node, next);
}

void *Deque__pop(Deque *self) {
    return Deque__pop_select(self, self->end);
}

void *Deque__pop_select(Deque *self, Node *node) {
    if (self == NULL) return NULL;
    if (node == NULL) return NULL;
    void *out = node->element;
    Deque__splice(self, node);
    Node__delete(node);
    return out;
}

void * Deque__pop_closest_element(Deque *self, void* element) {
    Node *node = Deque__search(self, element);
    // skip equal priority
    while (node && self->comparator(node->element, element) >= 0) {
        node = node->next;
    }
    if (!node) {
        // just regular pop
        return Deque__pop_select(self, self->end);
    }
    // currently at wrong priority, backtrack
    node = node->prev;
    if (!node) {
        // at start, just pop start
        return Deque__pop_select(self, self->start);
    }
    // else ok pop this
    return Deque__pop_select(self, node);
    // currently between nodes of unmatching priorities, compare
    // // Node *next = node->next;
    // // int difprev = node->priority - priority;
    // // int difnext = priority - next->priority;
    // // if (difnext <= difprev) {
    // //     return Deque__pop_select(self, next);
    // // }
    // // return Deque__pop_select(self, node);
}

size_t Deque__size(Deque *self) {
    size_t size = 0;
    for (Node *node = self->start; node; node = node->next) size++;
    return size;
}
