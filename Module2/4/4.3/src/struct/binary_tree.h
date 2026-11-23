#ifndef INC_4_3_BINARY_TREE_H
#define INC_4_3_BINARY_TREE_H
#include <stdbool.h>
#include <stddef.h>

typedef int (*tree_comparator_t)(void*, void*);

typedef struct TreeNode {
    void* element;
    struct TreeNode* left;
    struct TreeNode* right;
} TreeNode;

TreeNode* TreeNode__create(void* element);
void TreeNode__delete(TreeNode* self);
void TreeNode__delete_with_children(TreeNode* self);
size_t TreeNode__size(TreeNode* self);

void TreeNode__insert(TreeNode** self_slot, void* element, tree_comparator_t comparator);
void TreeNode__remove(TreeNode** self_slot, void* element, tree_comparator_t comparator);
void TreeNode__rebalance(TreeNode** self_slot);
size_t TreeNode__height(TreeNode* self);
void TreeNode__RotateMinorLeft(TreeNode **node_slot);
void TreeNode__RotateMajorLeft(TreeNode **node_slot);
void TreeNode__RotateMinorRight(TreeNode **node_slot);
void TreeNode__RotateMajorRight(TreeNode **node_slot);
TreeNode *TreeNode__biggest(TreeNode* self);
TreeNode *TreeNode__smallest(TreeNode* self);
bool TreeNode__contains(TreeNode* self, void* element, tree_comparator_t comparator);

typedef struct Tree {
    TreeNode* root;
    tree_comparator_t comparator;
} Tree;

Tree* Tree__create(tree_comparator_t comparator);
void Tree__delete(Tree* self);
size_t Tree__size(Tree* self);

void Tree__insert(Tree* self, void* element);
void Tree__remove(Tree* self, void* element);
bool Tree__contains(Tree* self, void* element);

#endif //INC_4_3_BINARY_TREE_H
