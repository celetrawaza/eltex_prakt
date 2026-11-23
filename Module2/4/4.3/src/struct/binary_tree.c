#include "binary_tree.h"

#include <stdio.h>
#include <stdlib.h>

static size_t max(size_t a, size_t b) {
    return a >= b ? a : b;
}
// static size_t abs(size_t a, size_t b) {
//     signed int dif = ((int)a)-(int)b;
//     if (dif < 0) dif = -dif;
//     return dif;
// }

TreeNode * TreeNode__create(void *element) {
    TreeNode *node = (TreeNode *)malloc(sizeof(TreeNode));
    node->element = element;
    node->left = NULL;
    node->right = NULL;
}

void TreeNode__delete(TreeNode *self) {
    if (self == NULL) return;
    free(self);
}

void TreeNode__delete_with_children(TreeNode *self) {
    if (self == NULL) return;
    TreeNode__delete_with_children(self->left);
    TreeNode__delete_with_children(self->right);
    free(self);
}

Tree * Tree__create(tree_comparator_t comparator) {
    Tree *tree = (Tree *)malloc(sizeof(Tree));
    tree->root = NULL;
    tree->comparator = comparator;
    return tree;
}

void Tree__delete(Tree *self) {
    if (self == NULL) return;
    TreeNode__delete_with_children(self->root);
    free(self);
}

size_t TreeNode__size(TreeNode *self) {
    if (self == NULL) return 0;
    return 1 + TreeNode__size(self->left) + TreeNode__size(self->right);
}

size_t Tree__size(Tree *self) {
    return TreeNode__size(self->root);
}

void TreeNode__insert(TreeNode **self_slot, void *element, tree_comparator_t comparator) {
    if (self_slot == NULL) return;
    TreeNode *self = *self_slot;
    if (self == NULL) {
        *self_slot = TreeNode__create(element);
        return;
    }
    int cmp = comparator(element, self->element);
    if (cmp <= 0) {
        TreeNode__insert(&(self->left), element, comparator);
    } else {
        TreeNode__insert(&(self->right), element, comparator);
    }
    TreeNode__rebalance(self_slot);
}

void TreeNode__rebalance(TreeNode **self_slot) {
    if (self_slot == NULL) return;
    TreeNode *self = *self_slot;
    if (self == NULL) return;
    if (self->left == NULL && self->right == NULL) return;
    // int height_left = TreeNode__rebalance(&(self->left));
    // int height_right = TreeNode__rebalance(&(self->right));
    TreeNode__rebalance(&(self->left));
    TreeNode__rebalance(&(self->right));
    int height_left = TreeNode__height(self->left);
    int height_right = TreeNode__height(self->right);
    if (abs(height_left - height_right) < 2) {
        // all good
        return ;//1 + max(height_left, height_right);
    }
    // not good
    // determine rebalance type
    if (height_left < height_right) {
        // left turn
        TreeNode *a = self;
        TreeNode *b = a->right;
        TreeNode *L = a->left;
        TreeNode *R = b->right;
        TreeNode *c = b->left;
        if (TreeNode__height(c) <= TreeNode__height(R)) {
            TreeNode__RotateMinorLeft(self_slot);
        } else {
            TreeNode__RotateMajorLeft(self_slot);
        }
    } else {
        // right turn
        TreeNode *a = self;
        TreeNode *b = a->left;
        TreeNode *L = b->left;
        TreeNode *R = a->right;
        TreeNode *c = b->right;
        if (TreeNode__height(c) <= TreeNode__height(L)) {
            TreeNode__RotateMinorRight(self_slot);
        } else {
            TreeNode__RotateMajorRight(self_slot);
        }
    }
    // maybe return?
}

size_t TreeNode__height(TreeNode *self) {
    int out = 0;
    if (self == NULL) goto output;
    if (self->left == NULL && self->right == NULL) goto output;
    out = 1 + max(TreeNode__height(self->left), TreeNode__height(self->right));
    goto output;
output:
    // // just to check
    // if (out) fprintf(stderr, "Node height\t%d\n", out);
    return out;
}

void TreeNode__RotateMinorLeft(TreeNode **node_slot) {
    TreeNode *a = *node_slot;
    TreeNode *b = a->right;
    // TreeNode *L = a->left;
    TreeNode *C = b->left;
    // TreeNode *R = b->right;
    a->right = C;
    b->left = a;
    *node_slot = b;
}

void TreeNode__RotateMajorLeft(TreeNode **node_slot) {
    TreeNode *a = *node_slot;
    TreeNode *b = a->right;
    // TreeNode *L = a->left;
    // TreeNode *R = b->right;
    TreeNode *c = b->left;
    TreeNode *M = c->left;
    TreeNode *N = c->right;
    a->right = M;
    b->left = N;
    c->left = a;
    c->right = b;
    *node_slot = c;
}

void TreeNode__RotateMinorRight(TreeNode **node_slot) {
    TreeNode *a = *node_slot;
    TreeNode *b = a->left;
    // TreeNode *L = b->left;
    TreeNode *C = b->right;
    // TreeNode *R = a->right;
    a->left = C;
    b->right = a;
    *node_slot = b;
}

void TreeNode__RotateMajorRight(TreeNode **node_slot) {
    TreeNode *a = *node_slot;
    TreeNode *b = a->left;
    // TreeNode *L = b->left;
    // TreeNode *R = a->right;
    TreeNode *c = b->right;
    TreeNode *M = c->left;
    TreeNode *N = c->right;
    a->left = N;
    b->right = M;
    c->left = b;
    c->right = a;
    *node_slot = c;
}

void Tree__insert(Tree *self, void *element) {
    TreeNode__insert(&(self->root), element, self->comparator);
}

void TreeNode__remove(TreeNode **self_slot, void *element, tree_comparator_t comparator) {
    if (self_slot == NULL) return;
    TreeNode *self = *self_slot;
    if (self == NULL) return;
    int cmp = comparator(element, self->element);
    if (0 == cmp) {
        TreeNode *left = self->left;
        TreeNode *right = self->right;
        // int height_left = TreeNode__height(left);
        // int height_right = TreeNode__height(right);
        // relink
        TreeNode *candidate;
        TreeNode **candidate_path;
        candidate_path = &(self->left);
        candidate = TreeNode__biggest(*candidate_path);
        if (candidate == NULL) {
            candidate_path = &(self->right);
            candidate = TreeNode__smallest(*candidate_path);
        }
        if (candidate == NULL) {
            // can safely remove self
            TreeNode__delete(self);
            *self_slot = NULL;
            return;
        }
        self->element = candidate->element;
        TreeNode__remove(candidate_path, candidate->element, comparator); // ???
    } else if (cmp < 0) {
        TreeNode__remove(&(self->left), element, comparator);
    } else {
        TreeNode__remove(&(self->right), element, comparator);
    }
    // rebalance
    TreeNode__rebalance(self_slot);
}

void Tree__remove(Tree *self, void *element) {
    TreeNode__remove(&(self->root), element, self->comparator);
}

TreeNode * TreeNode__biggest(TreeNode *self) {
    if (self == NULL) return NULL;
    if (self->right == NULL) return self;
    return TreeNode__biggest(self->right);
}

TreeNode * TreeNode__smallest(TreeNode *self) {
    if (self == NULL) return NULL;
    if (self->left == NULL) return self;
    return TreeNode__smallest(self->left);
}

bool TreeNode__contains(TreeNode *self, void *element, tree_comparator_t comparator) {
    if (self == NULL) return false;
    int cmp = comparator(element, self->element);
    if (0 == cmp) {
        return true;
    }
    if (cmp < 0) {
        return TreeNode__contains(self->left, element, comparator);
    } else {
        return TreeNode__contains(self->right, element, comparator);
    }
}

bool Tree__contains(Tree *self, void *element) {
    return TreeNode__contains(self->root, element, self->comparator);
}
