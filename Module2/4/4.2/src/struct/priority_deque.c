#include "priority_deque.h"

#include <stdlib.h>

Node * Node__create(void *element, queue_priority_t priority) {
    Node *node = (Node *) malloc(sizeof(Node));
    node->element = element;
    node->priority = priority;
    node->next = NULL;
    node->prev = NULL;
    return node;
}

void Node__delete(Node *self) {
    if (!self) return;
    free(self);
}

Deque * Deque__create() {
    Deque * queue = (Deque *) malloc(sizeof(Deque));
    queue->start = NULL;
    queue->end = NULL;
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

Node *Deque__search(Deque *self, queue_priority_t priority) {
    Node* top_closest = self->start;
    while (top_closest && top_closest->priority > priority) {
        top_closest = top_closest->next;
    }
    // either at 1) NULL at end or 2) first element such as node.priority <= priority
    return top_closest;
}

void Deque__push(Deque *self, void *element) {
    Deque__push_priority(self, element, DEQUE_PRIORITY_MIN);
}

void Deque__push_priority(Deque *self, void *element, queue_priority_t priority) {
    Node *next = Deque__search(self, priority);
    Node *node = Node__create(element, priority);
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

void * Deque__pop_closest_element(Deque *self, queue_priority_t priority, queue_priority_t *extracted_priority) {
    queue_priority_t blank;
    if (extracted_priority == NULL) {extracted_priority = &blank;}
    Node *node = Deque__search(self, priority);
    // skip equal priority
    while (node && node->priority >= priority) {
        node = node->next;
    }
    if (!node) {
        // just regular pop
        *extracted_priority = self->end->priority;
        return Deque__pop_select(self, self->end);
    }
    // currently at wrong priority, backtrack
    node = node->prev;
    if (!node) {
        // at start, just pop start
        *extracted_priority = self->start->priority;
        return Deque__pop_select(self, self->start);
    }
    // currently between nodes of unmatching priorities, compare
    Node *next = node->next;
    int difprev = node->priority - priority;
    int difnext = priority - next->priority;
    if (difnext <= difprev) {
        *extracted_priority = next->priority;
        return Deque__pop_select(self, next);
    }
    *extracted_priority = node->priority;
    return Deque__pop_select(self, node);
}

size_t Deque__size(Deque *self) {
    size_t size = 0;
    for (Node *node = self->start; node; node = node->next) size++;
    return size;
}
