#ifndef INC_4_2_PRIORITY_DEQUE_H
#define INC_4_2_PRIORITY_DEQUE_H
#include <stddef.h>

typedef unsigned char queue_priority_t;
#define DEQUE_PRIORITY_MAX ((queue_priority_t)0)
#define DEQUE_PRIORITY_MIN ((queue_priority_t)255)

typedef struct Node {
    void* element;
    struct Node* next;
    struct Node* prev;
    queue_priority_t priority;
} Node;

Node *Node__create(void *element, queue_priority_t priority);
void Node__delete(Node *self);

typedef struct PDeque {
    Node* start;
    Node* end;
} Deque;

Deque *Deque__create();
void Deque__delete(Deque *self);

void Deque__push(Deque *self, void *element);
void Deque__push_priority(Deque *self, void *element, queue_priority_t priority);
void *Deque__pop(Deque *self);
void *Deque__pop_select(Deque *self, Node* node);
void * Deque__pop_closest_element(Deque *self, queue_priority_t priority, queue_priority_t *extracted_priority);
size_t Deque__size(Deque *self);

void Deque__splice(Deque *self, Node *node);
void Deque__insert(Deque *self, Node *node, Node *next);
Node *Deque__search(Deque *self, queue_priority_t priority);

#endif //INC_4_2_PRIORITY_DEQUE_H
