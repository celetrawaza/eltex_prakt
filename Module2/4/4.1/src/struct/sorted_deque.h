#ifndef INC_4_1_PRIORITY_DEQUE_H
#define INC_4_1_PRIORITY_DEQUE_H
#include <stddef.h>

typedef int (*queue_comparator_t)(void*, void*);

typedef struct Node {
    void* element;
    struct Node* next;
    struct Node* prev;
} Node;

Node *Node__create(void *element);
void Node__delete(Node *self);

typedef struct SDeque {
    Node* start;
    Node* end;
    queue_comparator_t comparator;
} Deque;

Deque *Deque__create(queue_comparator_t comparator);
void Deque__delete(Deque *self);

void Deque__push(Deque *self, void *element);
// void Deque__push_priority(Deque *self, void *element, queue_priority_t priority);
void *Deque__pop(Deque *self);
void *Deque__pop_select(Deque *self, Node* node);
void *Deque__pop_closest_element(Deque *self, void* element);
size_t Deque__size(Deque *self);

void *Deque__get_index(Deque *self, size_t index);
void *Deque__pop_index(Deque *self, size_t index);

void Deque__splice(Deque *self, Node *node);
void Deque__insert(Deque *self, Node *node, Node *next);
Node *Deque__search(Deque *self, void* element);

void Deque__update_element(Deque *self, void *element);

#endif //INC_4_1_PRIORITY_DEQUE_H
