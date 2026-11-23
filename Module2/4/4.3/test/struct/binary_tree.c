#include "struct/binary_tree.h"

#include <assert.h>
#include <stdlib.h>

#include "tests.h"

static int set1[] = {1,2,3,5,67,2,41,4,534,6,4557,45,634,523,5,326,3,74,74,623,5,236,37,4};

static int check_balance(TreeNode *node) {
    if (node == NULL) return 0;
    check_balance(node->left);
    check_balance(node->right);
    int height_l = TreeNode__height(node->left);
    int height_r = TreeNode__height(node->right);
    if (abs(height_l - height_r) >= 2) return 1;
    return 0;
}

static int comparator_int(void *a, void *b) {
    int out = *(int*)a - *(int*)b;
    // fprintf(stderr, "Comparing\t%d\t%d\treturn\t%d\n", *(int*)a, *(int*)b, out);
    return out;
}

int test_binary_tree_lifecycle() {
    int *values = set1;
    size_t length = sizeof(set1) / sizeof(set1[0]);

    Tree *tree = Tree__create(comparator_int);

    // insert
    size_t size = 0;
    for (int i = 0; i < length; i++) {
        Tree__insert(tree, &values[i]);
        assert(0==check_balance(tree->root));
        size++;
        assert(size == Tree__size(tree));
        for (int j = 0; j <= i; j++) {
            assert(Tree__contains(tree, &values[j]));
        }
    }
    // delete specific
    for (int i = 0; i < length; i++) {
        Tree__remove(tree, &values[i]);
        assert(0==check_balance(tree->root));
        size--;
        assert(size == Tree__size(tree));
        for (int j = i+1; j < length; j++) {
            assert(Tree__contains(tree, &values[j]));
        }
    }

    Tree__delete(tree);
    return 0;
}
