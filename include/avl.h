#ifndef AVL_H
#define AVL_H

#include "student.h"

/*
 * AVL tree (self-balancing BST) ordered by CGPA (high -> low), ties by roll.
 * - in-order traversal = rank list
 * - range query "CGPA between a and b" visits only the needed part of the tree
 * Height stays O(log n) so insert / delete / search are O(log n).
 * The tree does NOT own the students (the list does).
 */
typedef struct AVLNode {
    Student        *data;
    struct AVLNode *left;
    struct AVLNode *right;
    int             height;
} AVLNode;

typedef void (*VisitFn)(Student *s, void *ctx);

AVLNode *avl_insert(AVLNode *root, Student *s);
AVLNode *avl_delete(AVLNode *root, const Student *key);
void     avl_inorder(const AVLNode *root, VisitFn visit, void *ctx);
void     avl_range(const AVLNode *root, float min_cgpa, float max_cgpa, VisitFn visit, void *ctx);
int      avl_height(const AVLNode *n);
int      avl_count(const AVLNode *n);
int      avl_is_balanced(const AVLNode *n);   /* used by tests */
void     avl_free(AVLNode *root);

#endif
