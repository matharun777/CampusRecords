#include <stdlib.h>

#include "avl.h"

static int max(int a, int b) { return a > b ? a : b; }

int avl_height(const AVLNode *n) { return n ? n->height : 0; }

static void update_height(AVLNode *n)
{
    n->height = 1 + max(avl_height(n->left), avl_height(n->right));
}

static int balance_factor(const AVLNode *n)
{
    return n ? avl_height(n->left) - avl_height(n->right) : 0;
}

/*      y               x
 *     / \             / \
 *    x   C   ---->   A   y
 *   / \                 / \
 *  A   B               B   C        */
static AVLNode *rotate_right(AVLNode *y)
{
    AVLNode *x = y->left;
    y->left = x->right;
    x->right = y;
    update_height(y);
    update_height(x);
    return x;
}

static AVLNode *rotate_left(AVLNode *x)
{
    AVLNode *y = x->right;
    x->right = y->left;
    y->left = x;
    update_height(x);
    update_height(y);
    return y;
}

static AVLNode *rebalance(AVLNode *n)
{
    update_height(n);
    int bf = balance_factor(n);
    if (bf > 1) {                                   /* left heavy */
        if (balance_factor(n->left) < 0)            /* LR case */
            n->left = rotate_left(n->left);
        return rotate_right(n);                     /* LL case */
    }
    if (bf < -1) {                                  /* right heavy */
        if (balance_factor(n->right) > 0)           /* RL case */
            n->right = rotate_right(n->right);
        return rotate_left(n);                      /* RR case */
    }
    return n;
}

AVLNode *avl_insert(AVLNode *root, Student *s)
{
    if (!root) {
        AVLNode *n = malloc(sizeof *n);
        if (!n) return NULL;
        n->data = s;
        n->left = n->right = NULL;
        n->height = 1;
        return n;
    }
    int c = cmp_by_cgpa_desc(s, root->data);
    if (c < 0)      root->left = avl_insert(root->left, s);
    else if (c > 0) root->right = avl_insert(root->right, s);
    else            return root;                    /* duplicate - ignore */
    return rebalance(root);
}

static AVLNode *min_node(AVLNode *n)
{
    while (n->left) n = n->left;
    return n;
}

AVLNode *avl_delete(AVLNode *root, const Student *key)
{
    if (!root) return NULL;
    int c = cmp_by_cgpa_desc(key, root->data);
    if (c < 0) {
        root->left = avl_delete(root->left, key);
    } else if (c > 0) {
        root->right = avl_delete(root->right, key);
    } else {
        if (!root->left || !root->right) {          /* 0 or 1 child */
            AVLNode *child = root->left ? root->left : root->right;
            free(root);
            return child;
        }
        AVLNode *succ = min_node(root->right);      /* 2 children: use in-order successor */
        root->data = succ->data;
        root->right = avl_delete(root->right, succ->data);
    }
    return rebalance(root);
}

void avl_inorder(const AVLNode *root, VisitFn visit, void *ctx)
{
    if (!root) return;
    avl_inorder(root->left, visit, ctx);
    visit(root->data, ctx);
    avl_inorder(root->right, visit, ctx);
}

/* tree is ordered high CGPA -> low CGPA, so "left" means higher marks */
void avl_range(const AVLNode *root, float min_cgpa, float max_cgpa, VisitFn visit, void *ctx)
{
    if (!root) return;
    float g = root->data->cgpa;
    if (g <= max_cgpa)                     /* left subtree has CGPA >= g; skip it if g is already too high */
        avl_range(root->left, min_cgpa, max_cgpa, visit, ctx);
    if (g >= min_cgpa && g <= max_cgpa)
        visit(root->data, ctx);
    if (g >= min_cgpa)                     /* right subtree has CGPA <= g; skip it if g is already too low */
        avl_range(root->right, min_cgpa, max_cgpa, visit, ctx);
}

int avl_count(const AVLNode *n)
{
    return n ? 1 + avl_count(n->left) + avl_count(n->right) : 0;
}

int avl_is_balanced(const AVLNode *n)
{
    if (!n) return 1;
    int bf = balance_factor(n);
    return bf >= -1 && bf <= 1 &&
           n->height == 1 + max(avl_height(n->left), avl_height(n->right)) &&
           avl_is_balanced(n->left) && avl_is_balanced(n->right);
}

void avl_free(AVLNode *root)
{
    if (!root) return;
    avl_free(root->left);
    avl_free(root->right);
    free(root);
}
